/* Demo 3 - a thread waits for a change of shared state without spinning:
 * a condition variable, always with its mutex, always in a while.
 *   ./cond_demo        the worker sleeps in cond_wait; main sets ready after 2 s
 *   ./cond_demo spin   the same wait as a busy loop: lock, test, unlock, again
 *   ./cond_demo lost   the worker waits without testing ready, and main signals
 *                      first: the signal reaches nobody, the worker sleeps forever
 * The first two print how many times the worker looked at ready before it was set. */
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "errExit.h"

int ready = 0;
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;
int spin = 0;
int lost = 0;

void *worker(void *arg) {
    long checks = 0;                        // how many times ready was tested
    printf("  worker: waiting for the frame to be ready%s\n", spin ? " (spinning)" : "");
    fflush(stdout);
    if (lost)
        sleep(1);                           // late on purpose: main signals meanwhile
    pthread_mutex_lock(&lock);
    if (lost)
        pthread_cond_wait(&cond, &lock);    // wrong: no test of ready, and the signal went by
    while (!ready) {
        checks++;
        if (spin) {                         // busy waiting: release, retry, burn CPU
            pthread_mutex_unlock(&lock);
            pthread_mutex_lock(&lock);
        } else {
            pthread_cond_wait(&cond, &lock);  // sleeps; the mutex is released meanwhile
        }
    }
    pthread_mutex_unlock(&lock);
    printf("  worker: ready after %ld %s, compositing the frame\n", checks, spin ? "checks" : "wake-up(s)");
    return NULL;
}

int main(int argc, char *argv[]) {
    spin = argc > 1 && strcmp(argv[1], "spin") == 0;
    lost = argc > 1 && strcmp(argv[1], "lost") == 0;
    pthread_t tid;
    int rc = pthread_create(&tid, NULL, worker, NULL);
    if (rc != 0)
        errExitThread("pthread_create", rc);

    if (!lost)
        sleep(2);                           // rendering...
    pthread_mutex_lock(&lock);
    ready = 1;                              // the state: remembered
    pthread_cond_signal(&cond);             // the wake-up: not remembered
    pthread_mutex_unlock(&lock);
    printf("main: frame ready, worker signalled%s\n", lost ? " before it waited" : "");
    if (lost)
        printf("main: joining: the worker sleeps forever, Ctrl-C to end\n");

    pthread_join(tid, NULL);
    return 0;
}
