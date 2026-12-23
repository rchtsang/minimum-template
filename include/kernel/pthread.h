/*
 * Kernel side of user POSIX-style pthreads (<pthread.h>). Since HW4.
 * All [student].
 *
 * Distinct from internal kernel threads (<kernel/kthread.h>): user pthreads
 * live in the same unified struct task table, share the calling process's
 * tgid, refcounted fd_table (and from HW5 its refcounted address_space plus a
 * dedicated user-stack slot), and are joined only by sibling threads in the
 * same process.
 *
 * The supplied user/lib/pthread.c passes a user-side trampoline as `entry` so
 * returning from start_routine(arg) calls pthread_exit(ret) in user mode
 * without needing a kernel-injected trampoline in HW5.
 */
#ifndef KERNEL_PTHREAD_H
#define KERNEL_PTHREAD_H

#include <uapi/types.h>

/* Maximum concurrent threads (including main thread) in a single process. */
#define PTHREADS_PER_PROC_MAX 4

/*
 * Creates a sibling thread in the calling process (same tgid, shared fd_table)
 * that starts executing entry(start_routine, arg). Returns the new tid (> 0),
 * -EINVAL on invalid arguments, or -EAGAIN if the process already has
 * PTHREADS_PER_PROC_MAX live/unjoined threads or the task table is full.
 */
tid_t task_pthread_create(void (*entry)(void *(*)(void *), void *),
                          void *(*start_routine)(void *), void *arg);

/*
 * Blocks until sibling thread `tid` in the same process (tgid) exits, reaps
 * its task slot and kernel stack, and stores its return value in *retval (if
 * non-NULL). Returns 0 on success, -EDEADLK if `tid` is the caller, -EINVAL if
 * `tid` is not a joinable pthread in the calling process, or -ESRCH if absent.
 */
int task_pthread_join(tid_t tid, void **retval);

/* Ends the calling pthread with `retval` and wakes any joiner. */
void task_pthread_exit(void *retval) __attribute__((noreturn));

/* Returns the calling task's unique thread ID (tid). */
tid_t task_current_tid(void);

#endif
