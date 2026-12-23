/*
 * Safe user-memory access (Linux uaccess style). Since HW2. All [student].
 *
 * Keep this in its own module (e.g., kernel/uaccess.c), separate from system
 * call dispatch:
 *   - HW2-HW4: programs are linked in kernel space, so these helpers perform
 *     plain byte copies (checking length/NUL bounds).
 *   - HW5+: programs run in user mode with their own page tables. Upgrade only
 *     this module to walk the current task's page tables (as_walk()) and verify
 *     that every touched byte lies in mapped user memory with the required
 *     read/write permission, returning -EFAULT otherwise.
 *
 * Rule for all syscall handlers: never dereference a program-supplied pointer
 * directly; always move data through these helpers so HW2-HW4 handlers remain
 * safe without changes when user mode arrives in HW5.
 */
#ifndef KERNEL_UACCESS_H
#define KERNEL_UACCESS_H

#include <stddef.h>

#include <uapi/errno.h>

/* Copies `len` bytes from program memory `user_src` into kernel buffer `dst`.
   Returns 0 on success or -EFAULT on an invalid/unreadable user address. */
int copy_from_user(void *dst, const void *user_src, size_t len);

/* Copies `len` bytes from kernel buffer `src` into program memory `user_dst`.
   Returns 0 on success or -EFAULT on an invalid/unwritable user address. */
int copy_to_user(void *user_dst, const void *src, size_t len);

/*
 * Copies a NUL-terminated string of at most `max` bytes (including the NUL)
 * from program memory `user_src` into kernel buffer `dst`.
 * Returns the string length (excluding the NUL) on success, -E2BIG if no NUL
 * appears within `max` bytes, or -EFAULT on an invalid user address.
 */
int copy_string_from_user(char *dst, const char *user_src, size_t max);

#endif
