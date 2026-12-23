/*
 * User-side POSIX-style pthread wrappers and return trampoline [supplied].
 *
 * Passing pthread_trampoline() into SYS_PTHREAD_CREATE ensures that returning
 * from start_routine(arg) invokes pthread_exit(ret) cleanly in user mode,
 * without a kernel-injected trampoline.
 */
#include <stddef.h>
#include <stdint.h>

#include <pthread.h>
#include <uapi/errno.h>
#include <uapi/syscall.h>

#ifdef MINIMUM_USER_MODULE
extern long __syscall4(long number, long a0, long a1, long a2, long a3);
#define CALL(number, a0, a1, a2, a3) \
    __syscall4((number), (long)(a0), (long)(a1), (long)(a2), (long)(a3))
#else
#include <kernel/panic.h>
#include <kernel/syscall.h>
#define CALL(number, a0, a1, a2, a3) \
    syscall_dispatch((number), (long)(a0), (long)(a1), (long)(a2), (long)(a3))
#endif

static void __attribute__((noreturn))
pthread_trampoline(void *(*start_routine)(void *), void *arg) {
    pthread_exit(start_routine(arg));
}

int pthread_create(pthread_t *thread, const pthread_attr_t *attr,
                   void *(*start_routine)(void *), void *arg) {
    if (thread == NULL || attr != NULL || start_routine == NULL) {
        return -EINVAL;
    }
    long tid = CALL(SYS_PTHREAD_CREATE,
                    (uintptr_t)pthread_trampoline,
                    (uintptr_t)start_routine,
                    (uintptr_t)arg, 0);
    if (tid < 0) {
        return (int)tid;
    }
    *thread = (pthread_t)tid;
    return 0;
}

int pthread_join(pthread_t thread, void **retval) {
    return (int)CALL(SYS_PTHREAD_JOIN, thread, (uintptr_t)retval, 0, 0);
}

void pthread_exit(void *retval) {
    CALL(SYS_PTHREAD_EXIT, (uintptr_t)retval, 0, 0, 0);
#ifdef MINIMUM_USER_MODULE
    for (;;) {
    }
#else
    panic("pthread_exit: SYS_PTHREAD_EXIT returned");
#endif
}

pthread_t pthread_self(void) {
    return (pthread_t)CALL(SYS_GETTID, 0, 0, 0, 0);
}
