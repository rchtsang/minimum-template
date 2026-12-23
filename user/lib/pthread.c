/*
 * User-side POSIX-style pthread wrappers and return trampoline [supplied].
 *
 * Passing pthread_trampoline() into SYS_PTHREAD_CREATE ensures that returning
 * from start_routine(arg) invokes pthread_exit(ret) cleanly in user mode once
 * user address spaces arrive in HW5, without a kernel-injected trampoline.
 */
#include <stddef.h>
#include <stdint.h>

#include <kernel/panic.h>
#include <kernel/syscall.h>
#include <pthread.h>
#include <uapi/errno.h>

static void __attribute__((noreturn))
pthread_trampoline(void *(*start_routine)(void *), void *arg) {
    pthread_exit(start_routine(arg));
}

int pthread_create(pthread_t *thread, const pthread_attr_t *attr,
                   void *(*start_routine)(void *), void *arg) {
    if (thread == NULL || attr != NULL || start_routine == NULL) {
        return -EINVAL;
    }
    long tid = syscall_dispatch(SYS_PTHREAD_CREATE,
                                (long)(uintptr_t)pthread_trampoline,
                                (long)(uintptr_t)start_routine,
                                (long)(uintptr_t)arg, 0);
    if (tid < 0) {
        return (int)tid;
    }
    *thread = (pthread_t)tid;
    return 0;
}

int pthread_join(pthread_t thread, void **retval) {
    return (int)syscall_dispatch(SYS_PTHREAD_JOIN, (long)thread,
                                 (long)(uintptr_t)retval, 0, 0);
}

void pthread_exit(void *retval) {
    syscall_dispatch(SYS_PTHREAD_EXIT, (long)(uintptr_t)retval, 0, 0, 0);
    panic("pthread_exit: SYS_PTHREAD_EXIT returned");
}

pthread_t pthread_self(void) {
    return (pthread_t)syscall_dispatch(SYS_GETTID, 0, 0, 0, 0);
}
