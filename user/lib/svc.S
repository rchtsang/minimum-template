/*
 * ARM user-mode system call trap stub [supplied, HW5].
 *
 * long __syscall4(long number, long a0, long a1, long a2, long a3)
 *
 * Calling convention (matches kernel svc_handler in platform/vectors.S):
 *   r7    = system call number
 *   r0-r3 = up to four word arguments
 *   r0    = return value (or negative errno)
 */
.syntax unified
.cpu cortex-a9
.arm

.text
.global __syscall4
.type __syscall4, %function
__syscall4:
    push {r4, r7}
    ldr r4, [sp, #8]        @ 5th C argument (a3) from caller stack
    mov r7, r0              @ syscall number
    mov r0, r1              @ a0
    mov r1, r2              @ a1
    mov r2, r3              @ a2
    mov r3, r4              @ a3
    svc #0
    pop {r4, r7}
    bx lr
