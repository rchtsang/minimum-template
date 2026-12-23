/*
 * Sleeping synchronization primitives. Since HW4. All [student].
 * Built on HW3's wait queues (sched_block / sched_wake_*).
 *
 * Concrete struct layouts are defined here so kernel subsystems and supplied
 * selftests can instantiate mutexes, semaphores, and condition variables
 * directly. User programs access counting semaphores via <semaphore.h>.
 *
 * MUTEX + CONDITION VARIABLE USAGE PATTERN (Mesa semantics)
 * ---------------------------------------------------------
 *     mutex_lock(&lock);
 *     while (!predicate) {
 *         cond_wait(&cv, &lock);   // atomically releases lock & blocks;
 *     }                            // re-acquires lock before returning
 *     // ... predicate holds with lock held ...
 *     mutex_unlock(&lock);
 *
 * Because cond_wait() uses Mesa semantics, another task may run between
 * cond_signal() and the woken waiter re-acquiring `lock`, so ALWAYS re-check
 * `predicate` in a `while` loop, never an `if`.
 */
#ifndef KERNEL_SYNC_H
#define KERNEL_SYNC_H

#include <stdbool.h>

#include <kernel/sched.h>

struct mutex {
    bool locked;
    void *owner;            /* current owner task, or NULL */
    struct waitq waiters;
};

struct semaphore {
    unsigned count;
    struct waitq waiters;
};

struct condvar {
    struct waitq waiters;
};

/* Initializes an unlocked mutex. */
void mutex_init(struct mutex *m);
/* Acquires `m`, blocking on m->waiters while already locked. */
void mutex_lock(struct mutex *m);
/* Releases `m` and wakes one waiter. Must be called only by the owner. */
void mutex_unlock(struct mutex *m);

/* Initializes a counting semaphore with starting count `value`. */
void semaphore_init(struct semaphore *s, unsigned value);
/* Decrements count, blocking on s->waiters while count == 0. */
void semaphore_down(struct semaphore *s);
/* Increments count and wakes one waiter. */
void semaphore_up(struct semaphore *s);

/* Initializes a condition variable. */
void cond_init(struct condvar *c);
/*
 * Atomically releases `m` (caller must hold it) and blocks on `c->waiters`
 * without losing wakeups, then re-acquires `m` before returning.
 */
void cond_wait(struct condvar *c, struct mutex *m);
/* Wakes one task waiting on `c` (no-op if none). */
void cond_signal(struct condvar *c);
/* Wakes all tasks waiting on `c`. */
void cond_broadcast(struct condvar *c);

#endif
