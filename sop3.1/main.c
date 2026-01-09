#include <math.h>
#include <pthread.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define MAXLINE 4096
#define DEFAULT_THREADCOUNT 10
// #define DEFAULT_SAMPLESIZE 100

#define ERR(source) (perror(source), fprintf(stderr, "%s:%d\n", __FILE__, __LINE__), exit(EXIT_FAILURE))

typedef struct division {
    pthread_t tid;
    unsigned int seed;
    int *pL;
    pthread_mutex_t *pmxL;
    int checked;
} division;

volatile sig_atomic_t running = 1;


void sethandler(void (*f)(int), int sigNo)
{
    struct sigaction act;
    memset(&act, 0, sizeof(struct sigaction));
    act.sa_handler = f;
    if (-1 == sigaction(sigNo, &act, NULL))
        ERR("sigaction");
}

void sigInt(int sig) { running = 0; }

void *threadwork(void *arg);

void msleep(unsigned int milisec) {
    time_t sec = (int) (milisec / 1000);
    milisec = milisec - (sec * 1000);
    struct timespec req = {0};
    req.tv_sec = sec;
    req.tv_nsec = milisec * 1000000L;
    if (nanosleep(&req, &req)&&running==1)
        ERR("nanosleep");
}

int main(int argc, char **argv) {
    int threadCount = DEFAULT_THREADCOUNT;
    int L = 1;
    pthread_mutex_t mxL = PTHREAD_MUTEX_INITIALIZER;

    if (argc >= 2) {
        threadCount = atoi(argv[1]);
        if (threadCount <= 0) {
            ERR("thread count must be greater than 0");
        }
    }
    division *estimations = (division *) malloc(sizeof(division) * threadCount);
    if (estimations == NULL)
        ERR("Malloc error for estimation arguments!");
    srand(time(NULL));
    sethandler(sigInt, SIGINT);
    for (int i = 0; i < threadCount; i++) {
        estimations[i].seed = rand();
        estimations[i].pL = &L;
        estimations[i].pmxL = &mxL;
        estimations[i].checked =0;

    }
    for (int i = 0; i < threadCount; i++) {
        int err = pthread_create(&(estimations[i].tid), NULL, threadwork, &estimations[i]);
        if (err != 0)
            ERR("Couldn't create thread");
    }
    while (running) {
        msleep(100);
        for (int i = 0; i < threadCount; i++) {
            if (estimations[i].checked == 0) {
                msleep(100);
                i=0;
            }
        }
        pthread_mutex_lock(&mxL);
        L++;
        pthread_mutex_unlock(&mxL);
    }
    for (int i = 0; i < threadCount; i++)
        pthread_join(estimations[i].tid, NULL);

    free(estimations);
    return 0;
}

void *threadwork(void *arg) {
    division *args = (division *) arg;
    int M = rand_r(&args->seed) % 98 + 2;
    printf("%d\n", M);
    while (running){
        pthread_mutex_lock(args->pmxL);
        if (*args->pL % M == 0) {
            printf("%d is divisable by %d\n", *args->pL, M);
        }
        pthread_mutex_unlock(args->pmxL);
        args->checked++;
        msleep(100);

    }

    return NULL;
}
