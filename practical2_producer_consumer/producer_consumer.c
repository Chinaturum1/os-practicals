/*
 * Practical Session 2: Producer-Consumer Simulation
 * CSC 308 - Operating Systems, Week 6
 *
 * Objective: Implement the Producer-Consumer problem using POSIX
 * semaphores on a fixed-size circular buffer.
 *
 * Semaphores:
 *   mutex_sem - binary semaphore (1) protecting access to the buffer
 *   empty_sem - counts empty slots (starts at BUFFER_SIZE)
 *   full_sem  - counts full slots (starts at 0)
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

#define BUFFER_SIZE 5
#define NUM_ITEMS 15

int buffer[BUFFER_SIZE];
int in = 0, out = 0;

sem_t mutex_sem;
sem_t empty_sem;
sem_t full_sem;

void *producer(void *arg) {
    for (int i = 1; i <= NUM_ITEMS; i++) {
        sem_wait(&empty_sem);   /* wait for an empty slot */
        sem_wait(&mutex_sem);   /* lock the buffer */

        buffer[in] = i;
        printf("[Producer] produced item %-3d -> slot %d\n", i, in);
        in = (in + 1) % BUFFER_SIZE;

        sem_post(&mutex_sem);   /* unlock the buffer */
        sem_post(&full_sem);    /* signal one more full slot */

        usleep(150000); /* simulate work: producer is the faster one */
    }
    return NULL;
}

void *consumer(void *arg) {
    for (int i = 1; i <= NUM_ITEMS; i++) {
        sem_wait(&full_sem);    /* wait for a full slot */
        sem_wait(&mutex_sem);   /* lock the buffer */

        int item = buffer[out];
        printf("                    [Consumer] consumed item %-3d <- slot %d\n", item, out);
        out = (out + 1) % BUFFER_SIZE;

        sem_post(&mutex_sem);   /* unlock the buffer */
        sem_post(&empty_sem);   /* signal one more empty slot */

        usleep(300000); /* simulate work: consumer is the slower one */
    }
    return NULL;
}

int main() {
    pthread_t prod_thread, cons_thread;

    sem_init(&mutex_sem, 0, 1);
    sem_init(&empty_sem, 0, BUFFER_SIZE);
    sem_init(&full_sem, 0, 0);

    printf("=== Practical 2: Producer-Consumer Simulation ===\n");
    printf("Buffer size: %d | Items to produce/consume: %d\n\n", BUFFER_SIZE, NUM_ITEMS);

    pthread_create(&prod_thread, NULL, producer, NULL);
    pthread_create(&cons_thread, NULL, consumer, NULL);

    pthread_join(prod_thread, NULL);
    pthread_join(cons_thread, NULL);

    sem_destroy(&mutex_sem);
    sem_destroy(&empty_sem);
    sem_destroy(&full_sem);

    printf("\nAll %d items were produced and consumed safely.\n", NUM_ITEMS);
    printf("No buffer overflow, underflow, or deadlock occurred:\n");
    printf("- empty_sem blocked the producer whenever the buffer was full.\n");
    printf("- full_sem blocked the consumer whenever the buffer was empty.\n");
    printf("- mutex_sem ensured only one thread touched the buffer at a time.\n");

    return 0;
}
