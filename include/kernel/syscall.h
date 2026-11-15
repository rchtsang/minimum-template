/* Kernel side of the system call interface. Since HW2. */
#ifndef KERNEL_SYSCALL_H
#define KERNEL_SYSCALL_H

#include <stddef.h>

#include <uapi/errno.h>
#include <uapi/syscall.h>

/*
 * [student, HW2] Runs system call `number` with up to four word arguments and
 * returns its result or a negative errno (-ENOSYS for unknown numbers). The
 * program library (user/lib) calls this directly before HW5 and through
 * `svc #0` from HW5, so handlers must not assume either.
 */
long syscall_dispatch(long number, long a0, long a1, long a2, long a3);

/*
 * [student, HW2] Move bytes between a syscall's pointer arguments and the
 * kernel. Before HW5 these may be plain copies; from HW5 they must validate
 * that the range is mapped user memory with the needed permission and return
 * -EFAULT otherwise. Handlers must use only these to touch program memory.
 */
int copy_from_user(void *dst, const void *user_src, size_t len);
int copy_to_user(void *user_dst, const void *src, size_t len);
/*
 * Copies a NUL-terminated string of at most `max` bytes including the NUL.
 * Returns the string length, -E2BIG if it does not fit, or -EFAULT.
 */
int copy_string_from_user(char *dst, const char *user_src, size_t max);

#endif
