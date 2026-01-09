#include <stdio.h>
#include <ctype.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>


#define ERR(source) \
(perror(source), fprintf(stderr, "%s:%d\n", __FILE__, __LINE__), kill(0, SIGKILL), exit(EXIT_FAILURE))

struct dogargs {
    pthread_t tid;
    int *ptor;
    pthread_mutex_t *mutex;
    int n;
    unsigned int seed;
    int id;
    int *finish;
    pthread_mutex_t *finish_mutex;
};

struct sigargs {
    pthread_t tid;
    int *running;
    sigset_t *set;
};

void *dogwork(void *arg);

void *sighandel(void *arg);

void msleep(unsigned int milisec) {
    time_t sec = (int) (milisec / 1000);
    milisec = milisec - (sec * 1000);
    struct timespec req = {0};
    req.tv_sec = sec;
    req.tv_nsec = milisec * 1000000L;
    if (nanosleep(&req, &req))
        ERR("nanosleep");
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        ERR("usage: n(dlugosc) m(ilość psów) ");
    }
    int n = atoi(argv[1]);
    if (n < 20) {
        ERR("min 20 długość");
    }
    int m = atoi(argv[2]);
    if (m < 2) {
        ERR("min 2 psy");
    }
    int *tor = calloc(n, sizeof(int));
    if (tor == NULL) {
        ERR("malloc failed");
    }
    pthread_mutex_t *mutex = malloc(n * sizeof(pthread_mutex_t));
    if (mutex == NULL) {
        ERR("malloc failed");
    }
    int *finish = calloc(m, sizeof(int));
    if (finish == NULL) {
        ERR("malloc failed");
    }
    pthread_mutex_t finish_mutex = PTHREAD_MUTEX_INITIALIZER;

    for (int i = 0; i < n; i++)
        pthread_mutex_init(&mutex[i], NULL);

    struct sigargs *sar = calloc(1, sizeof(struct sigargs));

    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGINT);
    // block SIGINT in this thread and all threads created after this
    pthread_sigmask(SIG_BLOCK, &set, NULL);

    int running = 1;
    sar->running = &running;
    sar->set = &set;
    pthread_create(&sar->tid,NULL, sighandel, sar);


    struct dogargs *args = malloc(sizeof(struct dogargs) * m);
    srand(time(NULL));

    for (int i = 0; i < m; i++) {
        args[i].ptor = tor;
        args[i].mutex = mutex;
        args[i].n = n;
        args[i].seed = rand();
        args[i].id = i;
        args[i].finish = finish;
        args[i].finish_mutex = &finish_mutex;
    }
    for (int i = 0; i < m; i++) {
        if (pthread_create(&args[i].tid, NULL, dogwork, &args[i])) {
            ERR("create thread failed");
        }
    }

    while (running) {
        msleep(1000);
        for (int i = 0; i < n; i++) {
            pthread_mutex_lock(&mutex[i]);
            printf("%d ", tor[i]);
            pthread_mutex_unlock(&mutex[i]);
        }
        pthread_mutex_lock(&mutex[n - 1]);
        if (tor[n - 1] == m) {
            pthread_mutex_unlock(&mutex[n - 1]);
            printf("\n");
            break;
        }
        pthread_mutex_unlock(&mutex[n - 1]);
        printf("\n");
    }
    if (running == 0) {
        for (int i = 0; i < m; i++) {
            pthread_cancel(args->tid);
        }
        printf("due to bad weather the race was cancelled\n");
    } else {
        for (int i = 0; i < 3 && i < m; i++) {
            printf("%d miejsce zaja id %d\n", i + 1, finish[i]);
        }
    }

    for (int i = 0; i < m; i++) {
        pthread_join(args[i].tid,NULL);
    }

    for (int i = 0; i < n; i++) {
        pthread_mutex_destroy(&mutex[i]);
    }
    free(tor);
    free(mutex);
    free(args);
    free(finish);
    free(sar);
}

void *dogwork(void *arg) {
    struct dogargs *args = arg;
    int position = 0, f1 = 0, f2 = 0;
    pthread_mutex_lock(&args->mutex[position]);
    args->ptor[position]++;
    pthread_mutex_unlock(&args->mutex[position]);
    while (1) {
        int old_position = position;
        int timetosleep = 200 + rand_r(&args->seed) % 1320;
        msleep(timetosleep);
        int steps = 1 + rand_r(&args->seed) % 5;
        position = position + steps;
        if (position >= args->n)
            position = 2 * (args->n - 1) - position;

        pthread_mutex_lock(&args->mutex[position]);
        if (args->n - 1 == position) {
            f1 = 1;
        }
        if (args->ptor[position] != 0) {
            f2 = 1;
        }
        pthread_mutex_unlock(&args->mutex[position]);
        if (f2 == 1) {
            printf("wof wof\n");
            f2 = 0;
        }
        printf("id %d pos %d dotarłem do końca %d\n", args->id, position, f1);
        pthread_mutex_lock(&args->mutex[old_position]);
        args->ptor[old_position]--;
        pthread_mutex_unlock(&args->mutex[old_position]);
        pthread_mutex_lock(&args->mutex[position]);
        args->ptor[position]++;
        pthread_mutex_unlock(&args->mutex[position]);
        if (f1 == 1) {
            pthread_mutex_lock(&args->mutex[position]);
            int place = args->ptor[position];
            pthread_mutex_unlock(&args->mutex[position]);
            printf("id %d dobiegłem %d\n", args->id, place);
            pthread_mutex_lock(args->finish_mutex);
            args->finish[place - 1] = args->id;
            pthread_mutex_unlock(args->finish_mutex);
            return NULL;
        }
    }
    return NULL;
}

void *sighandel(void *arg) {
    struct sigargs *args = arg;
    int signo;
    sigwait(args->set, &signo);
    *args->running = 0;
    return NULL;
}
