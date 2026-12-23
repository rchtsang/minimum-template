/*
 * Counting semaphores for user programs. Since HW4.
 *
 * Follows the POSIX unnamed semaphore interface; `pshared` must be 0 (shared
 * among the calling process's threads; non-zero `pshared` returns -EINVAL).
 *
 * Return convention: 0 on success, or a negative errno on failure (-EINVAL,
 * -EAGAIN if semaphore slots are exhausted, -EBUSY on sem_destroy with waiters).
 */
#ifndef SEMAPHORE_H
#define SEMAPHORE_H

typedef struct {
    int handle;   /* kernel semaphore handle */
} sem_t;

int sem_init(sem_t *sem, int pshared, unsigned value);
int sem_wait(sem_t *sem);
int sem_post(sem_t *sem);
int sem_destroy(sem_t *sem);

#endif
