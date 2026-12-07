#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include "common.h"

#define MAX_CLIENTS 64
#define MAX_GROUPS  32
#define MAX_MEMBERS 32

typedef struct {
    int      used;
    char     login[NAME];
    Channel *ch;
} Client;

typedef struct {
    int  used;
    char name[NAME];
    int  count;
    char members[MAX_MEMBERS][NAME];
} Group;

static Client clients[MAX_CLIENTS];
static Group  groups[MAX_GROUPS];

static Client *find_client(const char *login) {
    for (int i = 0; i < MAX_CLIENTS; i++)
        if (clients[i].used && strcmp(clients[i].login, login) == 0)
            return &clients[i];
    return NULL;
}

static Group *find_group(const char *name) {
    for (int i = 0; i < MAX_GROUPS; i++)
        if (groups[i].used && strcmp(groups[i].name, name) == 0)
            return &groups[i];
    return NULL;
}

static int member_index(Group *g, const char *login) {
    for (int i = 0; i < g->count; i++)
        if (strcmp(g->members[i], login) == 0) return i;
    return -1;
}

static void remove_member(Group *g, int idx) {
    for (int i = idx; i < g->count - 1; i++)
        strcpy(g->members[i], g->members[i + 1]);
    g->count--;
    if (g->count == 0) g->used = 0;
}

static void send_to(Client *c, int type, const char *from, const char *to,
                    const char *text) {
    Msg m;
    memset(&m, 0, sizeof m);
    m.type = type;
    snprintf(m.from, NAME, "%s", from);
    snprintf(m.to, NAME, "%s", to);
    snprintf(m.text, TEXT, "%s", text);
    if (!queue_push(&c->ch->to_client, &m))
        printf("очередь клиента %s переполнена, сообщение потеряно\n", c->login);
}

static void reply(Client *c, const char *text) {
    send_to(c, MSG_REPLY, "server", c->login, text);
}

static void handle(Client *me, Msg *m) {
    Client *dst;
    Group *g;
    char buf[TEXT];

    switch (m->type) {
    case MSG_PRIVATE:
        dst = find_client(m->to);
        if (!dst) reply(me, "пользователь не найден");
        else send_to(dst, MSG_PRIVATE, me->login, dst->login, m->text);
        break;

    case MSG_GROUP:
        g = find_group(m->to);
        if (!g) { reply(me, "группа не найдена"); break; }
        if (member_index(g, me->login) < 0) {
            reply(me, "вы не состоите в этой группе");
            break;
        }
        for (int i = 0; i < g->count; i++) {
            if (strcmp(g->members[i], me->login) == 0) continue;
            dst = find_client(g->members[i]);
            if (dst) send_to(dst, MSG_GROUP, me->login, g->name, m->text);
        }
        break;

    case MSG_CREATE:
        if (!valid_name(m->to)) { reply(me, "некорректное имя группы"); break; }
        if (find_group(m->to)) { reply(me, "такая группа уже есть"); break; }
        g = NULL;
        for (int i = 0; i < MAX_GROUPS; i++)
            if (!groups[i].used) { g = &groups[i]; break; }
        if (!g) { reply(me, "слишком много групп"); break; }
        memset(g, 0, sizeof *g);
        g->used = 1;
        snprintf(g->name, NAME, "%s", m->to);
        snprintf(g->members[0], NAME, "%s", me->login);
        g->count = 1;
        snprintf(buf, TEXT, "группа %s создана", g->name);
        reply(me, buf);
        break;

    case MSG_JOIN:
        g = find_group(m->to);
        if (!g) { reply(me, "группа не найдена"); break; }
        if (member_index(g, me->login) >= 0) { reply(me, "вы уже в группе"); break; }
        if (g->count >= MAX_MEMBERS) { reply(me, "группа заполнена"); break; }
        snprintf(g->members[g->count++], NAME, "%s", me->login);
        snprintf(buf, TEXT, "вы вступили в группу %s", g->name);
        reply(me, buf);
        snprintf(buf, TEXT, "%s вступил в группу", me->login);
        for (int i = 0; i < g->count - 1; i++) {
            dst = find_client(g->members[i]);
            if (dst) send_to(dst, MSG_GROUP, "server", g->name, buf);
        }
        break;

    case MSG_LEAVE: {
        g = find_group(m->to);
        int idx = g ? member_index(g, me->login) : -1;
        if (idx < 0) { reply(me, "вы не состоите в такой группе"); break; }
        char gname[NAME];
        snprintf(gname, NAME, "%s", g->name);
        remove_member(g, idx);
        snprintf(buf, TEXT, "вы вышли из группы %s", gname);
        reply(me, buf);
        if (g->used) {
            snprintf(buf, TEXT, "%s вышел из группы", me->login);
            for (int i = 0; i < g->count; i++) {
                dst = find_client(g->members[i]);
                if (dst) send_to(dst, MSG_GROUP, "server", gname, buf);
            }
        }
        break;
    }

    default:
        reply(me, "неизвестная команда");
    }
}

static void drop_client(Client *c) {
    for (int i = 0; i < MAX_GROUPS; i++) {
        if (!groups[i].used) continue;
        int idx = member_index(&groups[i], c->login);
        if (idx >= 0) remove_member(&groups[i], idx);
    }
    printf("клиент %s вышел\n", c->login);
    char name[NAME + 8];
    shm_name(name, sizeof name, c->login);
    munmap(c->ch, sizeof(Channel));
    shm_unlink(name);
    c->used = 0;
}

static int register_client(const char *login) {
    if (!valid_name(login)) return 1;
    if (find_client(login)) return 1;

    Client *c = NULL;
    for (int i = 0; i < MAX_CLIENTS; i++)
        if (!clients[i].used) { c = &clients[i]; break; }
    if (!c) return 2;

    char name[NAME + 8];
    shm_name(name, sizeof name, login);
    int fd = shm_open(name, O_RDWR, 0666);
    if (fd < 0) return 2;
    void *p = mmap(NULL, sizeof(Channel), PROT_READ | PROT_WRITE,
                   MAP_SHARED, fd, 0);
    close(fd);
    if (p == MAP_FAILED) return 2;

    c->used = 1;
    snprintf(c->login, NAME, "%s", login);
    c->ch = (Channel *)p;
    printf("клиент %s подключился\n", login);
    return 0;
}

static void on_sigint(int sig) {
    (void)sig;
    shm_unlink(SERVER_SHM);
    _exit(0);
}

int main(void) {
    signal(SIGINT, on_sigint);
    setvbuf(stdout, NULL, _IOLBF, 0);

    shm_unlink(SERVER_SHM);
    int fd = shm_open(SERVER_SHM, O_CREAT | O_RDWR, 0666);
    if (fd < 0) { perror("shm_open"); return 1; }
    if (ftruncate(fd, sizeof(Register)) < 0) { perror("ftruncate"); return 1; }
    Register *reg = mmap(NULL, sizeof(Register), PROT_READ | PROT_WRITE,
                         MAP_SHARED, fd, 0);
    if (reg == MAP_FAILED) { perror("mmap"); return 1; }
    close(fd);
    atomic_store(&reg->state, 0);

    printf("сервер запущен, ждём клиентов (Ctrl+C - остановить)\n");

    while (1) {
        if (atomic_load(&reg->state) == 2) {
            char login[NAME];
            snprintf(login, NAME, "%s", reg->login);
            reg->result = register_client(login);
            atomic_store(&reg->state, 3);
        }

        for (int i = 0; i < MAX_CLIENTS; i++) {
            Client *c = &clients[i];
            Msg m;
            while (c->used && queue_pop(&c->ch->to_server, &m)) {
                snprintf(m.from, NAME, "%s", c->login);
                m.to[NAME - 1] = 0;
                m.text[TEXT - 1] = 0;
                if (m.type == MSG_QUIT) {
                    drop_client(c);
                    break;
                }
                handle(c, &m);
            }
        }

        usleep(5000);
    }
}