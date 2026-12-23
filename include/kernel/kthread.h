/*
 * Internal kernel threads (Linux kthread style: mm == NULL). Since HW3.
 * All [student].
 *
 * Kernel threads live in the unified struct task table alongside processes,
 * run strictly in SVC mode with no user address space (mm == NULL), and are
 * internal to the kernel (not exposed as a user API). The HW3 idle thread is
 * itself a kernel thread.
 */
#ifndef KERNEL_KTHREAD_H
#define KERNEL_KTHREAD_H

#include <uapi/types.h>

typedef int (*kthread_fn_t)(void *arg);

/*
 * Creates a kernel thread running fn(arg) in SVC mode on its own kernel stack
 * from kstack_alloc(). Enqueues it at the tail of the ready queue and returns
 * its tid, or -EAGAIN if the task table or kernel stack pool is exhausted.
 */
tid_t kthread_create(kthread_fn_t fn, void *arg);

/*
 * Blocks until kernel thread `tid` exits, reaps its task slot and kernel stack,
 * and stores its return value in *retval (if non-NULL). Returns 0 on success,
 * -EINVAL if `tid` is the caller or not a kernel thread, or -ESRCH if no such
 * joinable kernel thread exists.
 */
int kthread_join(tid_t tid, int *retval);

/* Ends the current kernel thread with `retval`. Returning from fn() does the same. */
void kthread_exit(int retval) __attribute__((noreturn));

#endif
