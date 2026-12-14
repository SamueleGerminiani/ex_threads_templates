/* Demo 5 - a signal sent to nobody is lost: the condition variable does not count.
 * The worker waits without testing any shared state, and main signals before
 * the worker is waiting: the worker sleeps forever. Ctrl-C to end.
 * Compare with cond_demo: there the worker tests ready in a while, so a signal
 * that came early does no harm. */
#include <pthread.h>
#include <stdio.h>
#include <unistd.h>

#include "errExit.h"

int ready = 0;
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;

void *worker(void *arg) {
    printf("  worker: still rendering, back in 1 s\n");
    fflush(stdout);
    sleep(1);                               // meanwhile main signals: to nobody
    printf("  worker: now waiting for the signal\n");
    fflush(stdout);
    pthread_mutex_lock(&lock);
    pthread_cond_wait(&cond, &lock);        // wrong: ready is never tested
    pthread_mutex_unlock(&lock);
    printf("  worker: woken up, compositing the frame\n");   // never printed
    return NULL;
}

int main(int argc, char *argv[]) {
    pthread_t tid;
    int rc = pthread_create(&tid, NULL, worker, NULL);
    if (rc != 0)
        errExitThread("pthread_create", rc);

    pthread_mutex_lock(&lock);
    ready = 1;                              // set, but the worker never looks at it
    pthread_cond_signal(&cond);             // nobody is waiting: lost
    pthread_mutex_unlock(&lock);
    printf("main: frame ready, signalled at once: nobody was waiting\n");
    printf("main: joining: the worker never wakes up, Ctrl-C to end\n");

    pthread_join(tid, NULL);
    return 0;
}
