/*
 * Practical Session 4: Shared Memory Programming
 * CSC 308 - Operating Systems, Week 6
 *
 * Objective: Implement inter-process communication using shared memory
 * between a parent process and a forked child process, synchronized
 * with POSIX semaphores placed inside the shared segment.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <semaphore.h>

#define MSG_SIZE 256

typedef struct {
    sem_t parent_turn; /* posted by child when message is ready for parent */
    sem_t child_turn;  /* posted by parent when reply is ready for child   */
    char message[MSG_SIZE];
} shared_data_t;

int main() {
    printf("=== Practical 4: Shared Memory Programming ===\n\n");

    /* 1. Create a shared memory segment */
    key_t key = ftok(".", 65);
    if (key == -1) { perror("ftok"); exit(1); }

    int shmid = shmget(key, sizeof(shared_data_t), 0666 | IPC_CREAT);
    if (shmid == -1) { perror("shmget"); exit(1); }

    /* 2. Attach the segment in the parent before forking */
    shared_data_t *shm = (shared_data_t *)shmat(shmid, NULL, 0);
    if (shm == (void *)-1) { perror("shmat"); exit(1); }

    /* pshared = 1 because these semaphores are used across processes */
    sem_init(&shm->parent_turn, 1, 0);
    sem_init(&shm->child_turn, 1, 0);

    pid_t pid = fork();

    if (pid < 0) {
        perror("fork");
        exit(1);

    } else if (pid == 0) {
        /* --- Child process --- */
        shared_data_t *child_shm = (shared_data_t *)shmat(shmid, NULL, 0);
        if (child_shm == (void *)-1) { perror("shmat (child)"); exit(1); }

        /* 3. Write data from the child */
        strncpy(child_shm->message, "Hello from the CHILD process via shared memory!", MSG_SIZE - 1);
        printf("[Child]  wrote: \"%s\"\n", child_shm->message);

        sem_post(&child_shm->parent_turn); /* tell parent data is ready */
        sem_wait(&child_shm->child_turn);  /* wait for parent's reply   */

        /* 3. Read data written by the parent */
        printf("[Child]  read reply: \"%s\"\n", child_shm->message);

        shmdt(child_shm); /* detach (parent does the final cleanup) */
        exit(0);

    } else {
        /* --- Parent process --- */
        sem_wait(&shm->parent_turn); /* wait until child has written */

        /* 3. Read data written by the child */
        printf("[Parent] read:  \"%s\"\n", shm->message);

        /* 3. Write a reply from the parent */
        strncpy(shm->message, "Hello back from the PARENT process!", MSG_SIZE - 1);
        printf("[Parent] wrote reply: \"%s\"\n", shm->message);

        sem_post(&shm->child_turn); /* tell child the reply is ready */

        wait(NULL); /* wait for child to finish reading the reply */

        /* 5. Clean up: destroy semaphores, detach, then remove the segment */
        sem_destroy(&shm->parent_turn);
        sem_destroy(&shm->child_turn);
        shmdt(shm);
        shmctl(shmid, IPC_RMID, NULL);

        printf("\n[Parent] shared memory segment removed. Cleanup complete.\n");
    }

    return 0;
}
