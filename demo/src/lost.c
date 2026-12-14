/* Demo 5 - a signal sent to nobody is lost: the condition variable does not count.
 * The worker is late by one second; main sets ready and signals at once.
 *   ./lost_demo        the worker waits without testing ready: it sleeps forever, Ctrl-C
 *   ./lost_demo fix    the same, with while (!ready) around the wait: it never sleeps */
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "errExit.h"

int ready = 0;
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;
int fix = 0;

void *worker(void *arg) {
    printf("  worker: still rendering, back in 1 s\n");
    fflush(stdout);
    sleep(1);                               // meanwhile main signals: to nobody
    printf("  worker: back, %s\n", fix ? "testing ready before waiting" : "waiting for the signal");
    fflush(stdout);
    pthread_mutex_lock(&lock);
    if (fix) {
        while (!ready)                      // right: the state says it all, no wait needed
            pthread_cond_wait(&cond, &lock);
    } else {
        pthread_cond_wait(&cond, &lock);    // wrong: ready never tested, the signal went by
    }
    pthread_mutex_unlock(&lock);
    printf("  worker: ready, compositing the frame\n");
    return NULL;
}

int main(int argc, char *argv[]) {
    fix = argc > 1 && strcmp(argv[1], "fix") == 0;
    pthread_t tid;
    int rc = pthread_create(&tid, NULL, worker, NULL);
    if (rc != 0)
        errExitThread("pthread_create", rc);

    pthread_mutex_lock(&lock);
    ready = 1;                              // the state: remembered
    pthread_cond_signal(&cond);             // nobody is waiting: lost
    pthread_mutex_unlock(&lock);
    printf("main: frame ready, signalled at once: nobody was waiting\n");
    printf("main: joining%s\n", fix ? "" : ": the worker never wakes up, Ctrl-C to end");

    pthread_join(tid, NULL);
    return 0;
}
