CC = gcc
CFLAGS = -Wall -pthread

all: practical1 practical2 practical3 practical4

practical1:
	$(CC) $(CFLAGS) -o practical1_mutex/mutex_demo practical1_mutex/mutex_demo.c

practical2:
	$(CC) $(CFLAGS) -o practical2_producer_consumer/producer_consumer practical2_producer_consumer/producer_consumer.c

practical3:
	$(CC) $(CFLAGS) -o practical3_semaphore/semaphore_demo practical3_semaphore/semaphore_demo.c

practical4:
	$(CC) $(CFLAGS) -o practical4_shared_memory/shared_memory_demo practical4_shared_memory/shared_memory_demo.c

run:
	./practical1_mutex/mutex_demo
	./practical2_producer_consumer/producer_consumer
	./practical3_semaphore/semaphore_demo
	./practical4_shared_memory/shared_memory_demo

clean:
	rm -f practical1_mutex/mutex_demo
	rm -f practical2_producer_consumer/producer_consumer
	rm -f practical3_semaphore/semaphore_demo
	rm -f practical4_shared_memory/shared_memory_demo

.PHONY: all run clean practical1 practical2 practical3 practical4
