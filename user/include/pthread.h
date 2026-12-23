/*
 * POSIX-style threads for user programs. Since HW4.
 *
 * Distinct from internal kernel threads (<kernel/kthread.h>): these run as
 * sibling tasks sharing the calling process's tgid, file descriptor table, and
 * (from HW5) address space.
 *
 * Subset of POSIX pthreads (no attributes, detach, or cancel). Like all
 * minimum program APIs, failures return a negative errno (e.g. -EINVAL,
 * -EAGAIN, -ESRCH, -EDEADLK).
 */
#ifndef PTHREAD_H
#define PTHREAD_H

#include <uapi/types.h>

typedef tid_t pthread_t;
typedef void pthread_attr_t;    /* reserved; must be NULL */

int pthread_create(pthread_t *thread, const pthread_attr_t *attr,
                   void *(*start_routine)(void *), void *arg);
int pthread_join(pthread_t thread, void **retval);
void pthread_exit(void *retval) __attribute__((noreturn));
pthread_t pthread_self(void);

#endif
