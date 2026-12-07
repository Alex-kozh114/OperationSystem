#ifndef COMMON_H
#define COMMON_H

#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#define SLOTS 16
#define NAME 32
#define LOGIN_MAX 20
#define TEXT 256
#define SERVER_SHM "/chat_server"

enum {
    MSG_PRIVATE = 0,
    MSG_GROUP,
    MSG_CREATE,
    MSG_JOIN,
    MSG_LEAVE,
    MSG_REPLY,
    MSG_QUIT
};

typedef struct {
    int  type;
    char from[NAME];
    char to[NAME];
    char text[TEXT];
} Msg;

typedef struct {
    Msg slots[SLOTS];
    _Atomic int head;
    _Atomic int tail;
} Queue;

typedef struct {
    Queue to_server;
    Queue to_client;
} Channel;

typedef struct {
    _Atomic int state;
    char login[NAME];
    int  result;
} Register;

static inline void queue_init(Queue *q) {
    atomic_store(&q->head, 0);
    atomic_store(&q->tail, 0);
}

static inline int queue_push(Queue *q, const Msg *m) {
    int t = atomic_load(&q->tail);
    int next = (t + 1) % SLOTS;
    if (next == atomic_load(&q->head)) return 0;
    q->slots[t] = *m;
    atomic_store(&q->tail, next);
    return 1;
}

static inline int queue_pop(Queue *q, Msg *m) {
    int h = atomic_load(&q->head);
    if (h == atomic_load(&q->tail)) return 0;
    *m = q->slots[h];
    atomic_store(&q->head, (h + 1) % SLOTS);
    return 1;
}

static inline void shm_name(char *buf, size_t n, const char *login) {
    snprintf(buf, n, "/chat_%s", login);
}

static inline int valid_name(const char *s) {
    size_t len = strlen(s);
    if (len == 0 || len > LOGIN_MAX) return 0;
    for (size_t i = 0; i < len; i++) {
        char c = s[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '_'))
            return 0;
    }
    return 1;
}

#endif