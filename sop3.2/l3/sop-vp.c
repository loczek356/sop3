#include "video-player.h"
#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// TODO in stage 3
typedef struct circular_buffer {
    video_frame *buf[BUFFER_SIZE];
    unsigned int head;
    unsigned int mid;
    unsigned int tail;
} circular_buffer;

volatile sig_atomic_t running = 1;

void sethandler(void (*f)(int), int sigNo) {
    struct sigaction act;
    memset(&act, 0, sizeof(struct sigaction));
    act.sa_handler = f;
    if (-1 == sigaction(sigNo, &act, NULL))
        ERR("sigaction");
}

void sigInt() { running = 0; }

circular_buffer *circular_buffer_create() {
    circular_buffer *c = malloc(sizeof(circular_buffer));
    c->head = 2;
    c->mid = 1;
    c->tail = 0;

    return c;
}

void circular_buffer_push(circular_buffer *buffer, video_frame *frame) {
    buffer->buf[buffer->head] = frame;
    buffer->head = (buffer->head + 1) % BUFFER_SIZE;
}

void circular_buffer_transform(circular_buffer *buffer) {
    buffer->mid = (buffer->mid + 1) % BUFFER_SIZE;
}

video_frame *circular_buffer_pop(circular_buffer *buffer) {
    video_frame *ret = buffer->buf[buffer->tail];
    buffer->tail = (buffer->tail + 1) % BUFFER_SIZE;
    return ret;
}

void circular_buffer_destroy(circular_buffer *buffer) {
    free(buffer);
}

struct argsFun {
    // pthread_t tid;
    circular_buffer *pcbuf;
    pthread_mutex_t *pmxcbuf;
};


void *decodeFun(void *voidArgs);

void *transformFun(void *voidArgs);

void *displayFun(void *voidArgs);

int main(int argc, char *argv[]) {
    UNUSED(argc);
    UNUSED(argv);
    circular_buffer *cbuf = circular_buffer_create();
    pthread_mutex_t mxcbuf = PTHREAD_MUTEX_INITIALIZER;
    pthread_t tiddecode;
    pthread_t tidtransform;
    pthread_t tiddisplay;
    sethandler(sigInt,SIGINT);

    // one-thread video_frame flow example. You can remove those lines
    // video_frame* f = decode_frame();
    // transform_frame(f);
    // display_frame(f);
    struct argsFun *args = malloc(sizeof(struct argsFun));
    args->pcbuf = cbuf;
    args->pmxcbuf = &mxcbuf;
    cbuf->buf[0] = decode_frame();
    cbuf->buf[1] = decode_frame();

    if (pthread_create(&tiddecode, NULL, decodeFun, args))
        ERR("Couldn't create thread");
    if (pthread_create(&tidtransform, NULL, transformFun, args))
        ERR("Couldn't create thread");
    if (pthread_create(&tiddisplay, NULL, displayFun, args))
        ERR("Couldn't create thread");

    sigset_t set;
    sigfillset(&set);
    sigdelset(&set,SIGINT);
    sigsuspend(&set);
    printf("0\n");
    pthread_join(tiddecode, NULL);
    printf("1\n");
    pthread_join(tidtransform, NULL);
    printf("2\n");
    pthread_join(tiddisplay, NULL);
    printf("3\n");

    while ((args->pcbuf->tail) != args->pcbuf->head) {
        free(args->pcbuf->buf[args->pcbuf->tail]);
        circular_buffer_pop(args->pcbuf);
    }

    circular_buffer_destroy(cbuf);
    free(args);


    exit(EXIT_SUCCESS);
}

void *decodeFun(void *voidArgs) {
    struct argsFun *args = voidArgs;
    video_frame *newframe;
    while (running) {
        newframe = decode_frame();
        pthread_mutex_lock(args->pmxcbuf);
        while ((args->pcbuf->head + 1) % 16 == args->pcbuf->tail) {
            if (!running) {
                free(newframe);
                return NULL;
            }
            pthread_mutex_unlock(args->pmxcbuf);
            random_sleep(5, 1);
            pthread_mutex_lock(args->pmxcbuf);
        }
        circular_buffer_push(args->pcbuf, newframe);
        pthread_mutex_unlock(args->pmxcbuf);
    }

    return NULL;
}

void *transformFun(void *voidArgs) {
    struct argsFun *args = voidArgs;
    video_frame *nexttransformation;
    while (running) {
        pthread_mutex_lock(args->pmxcbuf);
        while ((args->pcbuf->mid + 1) % 16 == args->pcbuf->head) {
            // if (!running) {
            //     return NULL;
            // }
            pthread_mutex_unlock(args->pmxcbuf);
            random_sleep(5, 1);
            pthread_mutex_lock(args->pmxcbuf);
        }
        nexttransformation = args->pcbuf->buf[args->pcbuf->mid];
        pthread_mutex_unlock(args->pmxcbuf);
        transform_frame(nexttransformation);
        pthread_mutex_lock(args->pmxcbuf);
        circular_buffer_transform(args->pcbuf);
        pthread_mutex_unlock(args->pmxcbuf);
    }
    return NULL;
}

void *displayFun(void *voidArgs) {
    struct timespec prev;
    struct timespec now;
    struct argsFun *args = voidArgs;
    long timeToSleep;
    video_frame *nextdisplay;
    while (running) {
        if (clock_gettime(CLOCK_REALTIME, &prev))
            ERR("Failed to retrieve time!");
        pthread_mutex_lock(args->pmxcbuf);
        while ((args->pcbuf->tail + 1) % 16 == args->pcbuf->mid) {
            pthread_mutex_unlock(args->pmxcbuf);
            random_sleep(5, 1);
            pthread_mutex_lock(args->pmxcbuf);
        }
        nextdisplay = args->pcbuf->buf[args->pcbuf->tail];
        circular_buffer_pop(args->pcbuf);
        pthread_mutex_unlock(args->pmxcbuf);

        display_frame(nextdisplay);

        if (clock_gettime(CLOCK_REALTIME, &now))
            ERR("Failed to retrieve time!");
        time_t time_diff = ELAPSED(prev, now);
        timeToSleep = 33333333-time_diff;
        if (timeToSleep >= 0) {
            random_sleep(timeToSleep/1000000, 1);
        }
    }

    return NULL;
}
