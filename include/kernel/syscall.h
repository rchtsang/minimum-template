/*
 * Kernel side of the system call interface. Since HW2.
 *
 * Why fixed register arguments instead of C variadic (...)?
 *   From HW5 onward, user programs trap with `svc #0`, placing the syscall
 *   number in r7 and up to four word arguments in r0-r3. The kernel's
 *   svc_handler(struct trap_frame *tf) forwards those fixed hardware registers
 *   directly into syscall_dispatch(tf->r[7], tf->r[0], tf->r[1], tf->r[2],
 *   tf->r[3]). Using the same fixed signature in HW2-HW4 (when user/lib calls
 *   syscall_dispatch directly) means handlers never change at HW5 and avoids
 *   stdarg overhead over a hardware register frame.
 *
 * User-pointer copying lives in <kernel/uaccess.h>, separate from dispatch.
 */
#ifndef KERNEL_SYSCALL_H
#define KERNEL_SYSCALL_H

#include <uapi/errno.h>
#include <uapi/syscall.h>

/*
 * [student, HW2] Executes system call `number` with up to four word arguments
 * and returns its result or a negative errno (-ENOSYS for unknown numbers).
 * Handlers must touch pointer arguments only through <kernel/uaccess.h>.
 */
long syscall_dispatch(long number, long a0, long a1, long a2, long a3);

#endif
