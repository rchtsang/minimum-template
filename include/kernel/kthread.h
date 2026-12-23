/*
 * Internal kernel threads (Linux kthread style: mm == NULL). Since HW3.
 * All [student].
 *
 * Kernel threads share the same unified struct task table and scheduler as
 * processes, run strictly in SVC mode with no user address space (mm == NULL),
 * and are internal to the kernel (not exposed to user programs; user threads
 * arrive via the POSIX-style <pthread.h> API in HW4).
 *
 * Typical usage (e.g., in kernel subsystems or selftests):
 *
 * ```c run
 * static int worker(void *arg) {
 *     return (int)(uintptr_t)arg + 1;
 * }
 *
 * static void example(void) {
 *     tid_t tid = kthread_create(worker, (void *)41);
 *     int status = 0;
 *     TEST_REQUIRE(tid > 1, 1);
 *     TEST_REQUIRE(kthread_join(tid, &status) == 0, 2);
 *     TEST_REQUIRE(status == 42, 3);
 * }
 * ```
 */
#ifndef KERNEL_KTHREAD_H
#define KERNEL_KTHREAD_H

#include <uapi/types.h>

typedef int (*kthread_fn_t)(void *arg);

/*
 * Creates a kernel thread running fn(arg) in SVC mode on its own 8 KiB stack
 * from kstack_alloc(). Enqueues it at the tail of the ready queue and returns
 * its tid, or -EAGAIN if the task table or kernel stack pool is exhausted.
 */
tid_t kthread_create(kthread_fn_t fn, void *arg);

/*
 * Blocks on a wait queue until kernel thread `tid` exits, reaps its task slot
 * and kernel stack, and stores its return value in *retval (if non-NULL).
 * Returns 0 on success, -EINVAL if `tid` is the caller or not a kthread, or
 * -ESRCH if no such joinable kthread exists.
 */
int kthread_join(tid_t tid, int *retval);

/* Ends the current kernel thread with `retval`. Returning from fn() does the same. */
void kthread_exit(int retval) __attribute__((noreturn));

#endif
