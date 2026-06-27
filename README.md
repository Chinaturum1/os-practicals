# Operating Systems Practicals — Week 6 (CSC 308)

Four practical sessions on process/thread synchronization, implemented in C
on Linux using **pthreads**, **POSIX semaphores**, and **System V shared
memory**. Each practical is in its own folder with a single self-contained
`.c` file. A top-level `Makefile` builds all of them.

## Repo structure

```
.
├── Makefile
├── practical1_mutex/
│   └── mutex_demo.c
├── practical2_producer_consumer/
│   └── producer_consumer.c
├── practical3_semaphore/
│   └── semaphore_demo.c
└── practical4_shared_memory/
    └── shared_memory_demo.c
```

## Build & run

```bash
make            # builds all four programs
make run        # runs all four in sequence
make clean      # removes the compiled binaries
```

Or build/run one at a time, e.g.:

```bash
gcc -pthread -Wall -o practical1_mutex/mutex_demo practical1_mutex/mutex_demo.c
./practical1_mutex/mutex_demo
```

---

## Practical 1 — Mutex Lock Demonstration

**Objective:** show mutual exclusion using `pthread_mutex_t`.

Four threads each increment a shared counter 1,000,000 times. The program
runs the experiment once **without** a mutex and once **with** one, so the
difference is visible side by side.

**Key functions:** `pthread_mutex_init`, `pthread_mutex_lock`,
`pthread_mutex_unlock`, `pthread_mutex_destroy`

**Sample output:**
```
WITHOUT mutex -> Counter: 2000000   Expected: 4000000   [RACE CONDITION DETECTED]
WITH mutex    -> Counter: 4000000   Expected: 4000000   [OK - correct]
```
The unprotected count changes on every run (it's non-deterministic) and is
always *less than* expected, because `counter++` is not atomic — two threads
can read the same value before either writes back, so an increment gets
lost. The mutex forces each increment to happen atomically, so the protected
run always matches the expected total exactly.

---

## Practical 2 — Producer-Consumer Simulation

**Objective:** implement the classic Producer-Consumer problem with POSIX
semaphores over a fixed-size circular buffer.

A producer thread generates 15 items into a 5-slot circular buffer; a
consumer thread removes them. Three semaphores coordinate the threads:

| Semaphore   | Initial value | Purpose                              |
|-------------|----------------|---------------------------------------|
| `mutex_sem` | 1              | Binary lock — only one thread touches the buffer at a time |
| `empty_sem` | `BUFFER_SIZE`  | Counts empty slots; blocks producer when buffer is full |
| `full_sem`  | 0              | Counts full slots; blocks consumer when buffer is empty |

**Key functions:** `sem_init`, `sem_wait`, `sem_post`, `sem_destroy`

The producer is given a shorter `usleep` than the consumer so the buffer
fills up and you can watch the producer get blocked on `empty_sem` once it's
full — no overflow, no underflow, no deadlock.

---

## Practical 3 — Semaphore Implementation in C

**Objective:** compare a `pthread_mutex_t` against a binary `sem_t` for
protecting the same shared counter, then use a **counting** semaphore to
cap concurrent access to a simulated resource pool.

- Part A times 4 threads × 1,000,000 increments using a mutex, then again
  using a binary semaphore. Both reach the correct total; the mutex is
  marginally faster since it's a lighter-weight primitive for simple
  one-thread-at-a-time exclusion.
- Part B creates a counting semaphore initialized to 3 and launches 6
  threads that each try to "use" a shared resource. At any moment, at most
  3 threads are ever active inside the pool — verified by printing the
  live `active_count` as threads enter and leave.

**Key functions:** `sem_init`, `sem_wait`, `sem_post`, `pthread_mutex_lock`,
`pthread_mutex_unlock`

**Discussion — when would you use a counting semaphore over a mutex?**
Use a counting semaphore whenever *more than one* thread should be allowed
into a section at once — e.g. a pool of 3 database connections, a printer
queue, or a cap on concurrent API calls. A mutex can only ever let exactly
one thread in, so it can't express an "up to N at a time" rule by itself;
a counting semaphore can.

---

## Practical 4 — Shared Memory Programming

**Objective:** implement inter-process communication (IPC) between a parent
and a forked child process using System V shared memory, synchronized with
POSIX semaphores placed *inside* the shared segment itself.

Flow:
1. Parent creates a shared memory segment with `shmget()` and attaches it
   with `shmat()`.
2. Two semaphores (`parent_turn`, `child_turn`) are initialized inside the
   shared struct with `sem_init(..., 1, ...)` — the `pshared = 1` flag is
   what makes them usable across process boundaries, not just threads.
3. After `fork()`, the child attaches the same segment, writes a message,
   and posts `parent_turn`.
4. The parent waits on `parent_turn`, reads the child's message, writes a
   reply, and posts `child_turn`.
5. The child reads the reply, then both processes detach (`shmdt`) and the
   parent removes the segment with `shmctl(shmid, IPC_RMID, NULL)`.

**Key functions:** `shmget`, `shmat`, `shmdt`, `shmctl(IPC_RMID)`,
`sem_init`/`sem_wait`/`sem_post` (process-shared)

**Sample output:**
```
[Child]  wrote: "Hello from the CHILD process via shared memory!"
[Parent] read:  "Hello from the CHILD process via shared memory!"
[Parent] wrote reply: "Hello back from the PARENT process!"
[Child]  read reply: "Hello back from the PARENT process!"

[Parent] shared memory segment removed. Cleanup complete.
```
Verified with `ipcs -m` after the run — no leftover shared memory segments,
confirming the cleanup step worked.

**Applications:** this same pattern (shared memory + semaphores) underlies
high-performance IPC in database servers, web servers, scientific
computing, and real-time systems.
