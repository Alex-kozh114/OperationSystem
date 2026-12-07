#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/select.h>
#include <sys/time.h>
#include <sys/stat.h>
#include "common.h"

static Channel *ch;

static void send_msg(int type, const char *to, const char *text) {
    Msg m;
    memset(&m, 0, sizeof m);
    m.type = type;
    snprintf(m.to, NAME, "%s", to);
    snprintf(m.text, TEXT, "%s", text);
    if (!queue_push(&ch->to_server, &m))
        printf("Очередь переполнена, повторите позже\n");
}

static void print_incoming(const Msg *m) {
    if (m->type == MSG_PRIVATE)
        printf("\n[%s -> вам]: %s\n", m->from, m->text);
    else if (m->type == MSG_GROUP)
        printf("\n[%s] %s: %s\n", m->to, m->from, m->text);
    else
        printf("\n* %s\n", m->text);
    fflush(stdout);
}

static void print_help(void) {
    printf("Команды:\n"
           "  /msg <логин> <текст>     личное сообщение\n"
           "  /create <группа>         создать группу\n"
           "  /join <группа>           вступить в группу\n"
           "  /leave <группа>          выйти из группы\n"
           "  /group <группа> <текст>  написать в группу\n"
           "  /help                    эта справка\n"
           "  /quit                    выйти\n");
}

int main(int argc, char *argv[]) {
    if (argc == 3 && strcmp(argv[2], "--clean") == 0 && valid_name(argv[1])) {
        char n[NAME + 8];
        shm_name(n, sizeof n, argv[1]);
        shm_unlink(n);
        printf("Очищено\n");
        return 0;
    }
    if (argc != 2 || !valid_name(argv[1])) {
        printf("Запуск: %s <логин>  (буквы, цифры, _; до %d символов)\n",
               argv[0], LOGIN_MAX);
        return 1;
    }
    const char *login = argv[1];

    int sfd = shm_open(SERVER_SHM, O_RDWR, 0666);
    if (sfd < 0) { printf("Сервер не запущен\n"); return 1; }
    Register *reg = mmap(NULL, sizeof(Register), PROT_READ | PROT_WRITE,
                         MAP_SHARED, sfd, 0);
    if (reg == MAP_FAILED) { perror("mmap"); return 1; }
    close(sfd);

    char name[NAME + 8];
    shm_name(name, sizeof name, login);
    int fd = shm_open(name, O_CREAT | O_EXCL | O_RDWR, 0666);
    if (fd < 0) {
        printf("Логин занят. Если клиент с ним упал, выполните: %s %s --clean\n",
               argv[0], login);
        return 1;
    }
    if (ftruncate(fd, sizeof(Channel)) < 0) { perror("ftruncate"); return 1; }
    ch = mmap(NULL, sizeof(Channel), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (ch == MAP_FAILED) { perror("mmap"); return 1; }
    close(fd);
    queue_init(&ch->to_server);
    queue_init(&ch->to_client);

    while (1) {
        int expected = 0;
        if (atomic_compare_exchange_strong(&reg->state, &expected, 1)) break;
        usleep(10000);
    }
    snprintf(reg->login, NAME, "%s", login);
    atomic_store(&reg->state, 2);
    while (atomic_load(&reg->state) != 3) usleep(5000);
    int result = reg->result;
    atomic_store(&reg->state, 0);

    if (result != 0) {
        printf("Сервер отклонил регистрацию (логин занят или ошибка)\n");
        shm_unlink(name);
        return 1;
    }
    printf("Вы вошли как %s\n", login);
    print_help();

    setvbuf(stdin, NULL, _IONBF, 0);
    char line[TEXT + NAME + 16];
    char to[NAME], text[TEXT];
    Msg in;

    while (1) {
        while (queue_pop(&ch->to_client, &in))
            print_incoming(&in);

        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(0, &fds);
        struct timeval tv = {0, 50000};
        if (select(1, &fds, NULL, NULL, &tv) <= 0) continue;

        if (!fgets(line, sizeof line, stdin)) break;
        line[strcspn(line, "\n")] = 0;

        if (strncmp(line, "/msg ", 5) == 0) {
            if (sscanf(line, "/msg %31s %255[^\n]", to, text) == 2)
                send_msg(MSG_PRIVATE, to, text);
            else printf("Формат: /msg <логин> <текст>\n");
        } else if (strncmp(line, "/group ", 7) == 0) {
            if (sscanf(line, "/group %31s %255[^\n]", to, text) == 2)
                send_msg(MSG_GROUP, to, text);
            else printf("Формат: /group <группа> <текст>\n");
        } else if (strncmp(line, "/create ", 8) == 0) {
            if (sscanf(line, "/create %31s", to) == 1) send_msg(MSG_CREATE, to, "");
        } else if (strncmp(line, "/join ", 6) == 0) {
            if (sscanf(line, "/join %31s", to) == 1) send_msg(MSG_JOIN, to, "");
        } else if (strncmp(line, "/leave ", 7) == 0) {
            if (sscanf(line, "/leave %31s", to) == 1) send_msg(MSG_LEAVE, to, "");
        } else if (strcmp(line, "/help") == 0) {
            print_help();
        } else if (strcmp(line, "/quit") == 0) {
            break;
        } else if (line[0] != 0) {
            printf("Неизвестная команда, см. /help\n");
        }
    }

    send_msg(MSG_QUIT, "", "");
    return 0;
}