/*
 * Practical Session 1: Mutex Lock Demonstration
 * CSC 308 - Operating Systems, Week 6
 *
 * Objective: Demonstrate mutual exclusion using pthread mutex locks.
 * Multiple threads increment a shared counter. We run the experiment
 * once WITHOUT a mutex and once WITH a mutex, and compare the results.
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define NUM_THREADS 4
#define INCREMENTS_PER_THREAD 1000000

long counter = 0;
pthread_mutex_t lock;

/* Critical section protected by a mutex */
void *increment_with_mutex(void *arg) {
    for (int i = 0; i < INCREMENTS_PER_THREAD; i++) {
        pthread_mutex_lock(&lock);
        counter++;
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

/* Same critical section, unprotected -> race condition */
void *increment_without_mutex(void *arg) {
    for (int i = 0; i < INCREMENTS_PER_THREAD; i++) {
        counter++;
    }
    return NULL;
}

void run_demo(int use_mutex) {
    counter = 0;
    pthread_t threads[NUM_THREADS];

    if (use_mutex) {
        pthread_mutex_init(&lock, NULL);
    }

    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_create(&threads[i], NULL,
            use_mutex ? increment_with_mutex : increment_without_mutex, NULL);
    }
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    if (use_mutex) {
        pthread_mutex_destroy(&lock);
    }

    long expected = (long)NUM_THREADS * INCREMENTS_PER_THREAD;
    printf("%-12s -> Counter: %-9ld Expected: %-9ld %s\n",
        use_mutex ? "WITH mutex" : "WITHOUT mutex",
        counter, expected,
        counter == expected ? "[OK - correct]" : "[RACE CONDITION DETECTED]");
}

int main() {
    printf("=== Practical 1: Mutex Lock Demonstration ===\n");
    printf("%d threads x %d increments each\n\n", NUM_THREADS, INCREMENTS_PER_THREAD);

    /* Run unprotected version first to expose the race condition */
    run_demo(0);

    /* Run protected version to show mutual exclusion fixes it */
    run_demo(1);

    printf("\nObservation: without the mutex, threads interleave on the\n");
    printf("counter++ operation (read -> add -> write), so increments get\n");
    printf("lost. The mutex forces each increment to complete atomically,\n");
    printf("so the final value always matches the expected total.\n");

    return 0;
}
