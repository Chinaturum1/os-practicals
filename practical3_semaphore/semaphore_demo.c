/*
 * Practical Session 3: Semaphore Implementation in C
 * CSC 308 - Operating Systems, Week 6
 *
 * Objective: Compare mutex locks and binary semaphores for protecting
 * a shared resource, then experiment with a counting semaphore that
 * allows several threads into a "resource pool" simultaneously.
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>
#include <unistd.h>

#define NUM_THREADS 4
#define INCREMENTS 1000000

#define POOL_THREADS 6
#define POOL_SIZE 3

long counter = 0;
pthread_mutex_t mlock;
sem_t binsem;

void *inc_mutex(void *arg) {
    for (int i = 0; i < INCREMENTS; i++) {
        pthread_mutex_lock(&mlock);
        counter++;
        pthread_mutex_unlock(&mlock);
    }
    return NULL;
}

void *inc_semaphore(void *arg) {
    for (int i = 0; i < INCREMENTS; i++) {
        sem_wait(&binsem);
        counter++;
        sem_post(&binsem);
    }
    return NULL;
}

double run_test(void *(*fn)(void *)) {
    pthread_t threads[NUM_THREADS];
    struct timespec start, end;
    counter = 0;

    clock_gettime(CLOCK_MONOTONIC, &start);
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_create(&threads[i], NULL, fn, NULL);
    }
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }
    clock_gettime(CLOCK_MONOTONIC, &end);

    return (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
}

/* --- Counting semaphore demo: a "resource pool" of size POOL_SIZE --- */
sem_t pool_sem;
int active_count = 0;
pthread_mutex_t active_lock;

void *use_resource(void *arg) {
    long id = (long)arg;
    sem_wait(&pool_sem); /* only POOL_SIZE threads may pass at once */

    pthread_mutex_lock(&active_lock);
    active_count++;
    printf("Thread %ld entered the pool  | active now: %d\n", id, active_count);
    pthread_mutex_unlock(&active_lock);

    usleep(250000); /* simulate using the shared resource */

    pthread_mutex_lock(&active_lock);
    active_count--;
    printf("Thread %ld left the pool     | active now: %d\n", id, active_count);
    pthread_mutex_unlock(&active_lock);

    sem_post(&pool_sem);
    return NULL;
}

int main() {
    printf("=== Practical 3: Semaphore Implementation in C ===\n\n");

    /* Part A: mutex vs binary semaphore, same job, compare correctness + speed */
    pthread_mutex_init(&mlock, NULL);
    sem_init(&binsem, 0, 1);

    double mutex_time = run_test(inc_mutex);
    printf("[Mutex]     final counter = %-9ld time = %.4f sec\n", counter, mutex_time);

    double sem_time = run_test(inc_semaphore);
    printf("[Semaphore] final counter = %-9ld time = %.4f sec\n", counter, sem_time);
    printf("(Both reach the correct total; semaphores carry slightly more\n");
    printf("overhead than mutexes for simple binary exclusion.)\n\n");

    pthread_mutex_destroy(&mlock);
    sem_destroy(&binsem);

    /* Part B: counting semaphore allowing POOL_SIZE concurrent threads */
    printf("--- Counting semaphore: pool size = %d, threads = %d ---\n", POOL_SIZE, POOL_THREADS);
    sem_init(&pool_sem, 0, POOL_SIZE);
    pthread_mutex_init(&active_lock, NULL);

    pthread_t pool_threads[POOL_THREADS];
    for (long i = 0; i < POOL_THREADS; i++) {
        pthread_create(&pool_threads[i], NULL, use_resource, (void *)i);
    }
    for (int i = 0; i < POOL_THREADS; i++) {
        pthread_join(pool_threads[i], NULL);
    }

    sem_destroy(&pool_sem);
    pthread_mutex_destroy(&active_lock);

    printf("\nKey takeaway: semaphores are more flexible (counting), mutexes\n");
    printf("are simpler for strict one-thread-at-a-time exclusion.\n\n");
    printf("Discussion - when to use a counting semaphore over a mutex:\n");
    printf("Use a counting semaphore whenever up to N threads should be\n");
    printf("allowed into a section at once, e.g. a pool of %d database\n", POOL_SIZE);
    printf("connections, printer queues, or limiting concurrent API calls.\n");
    printf("A mutex can only ever allow exactly one thread in, so it can't\n");
    printf("express that 'up to N at a time' rule by itself.\n");

    return 0;
}
