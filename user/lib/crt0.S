/*
 * User-mode program entry stub [supplied, HW5].
 *
 * The kernel enters _start in ARM User mode (CPSR = 0x10) with:
 *   r0 = argc
 *   r1 = argv
 *   sp = 8-byte aligned top of the main user stack
 *
 * Returning from main() passes its return code to exit().
 */
.syntax unified
.cpu cortex-a9
.arm

.extern main
.extern exit

.section .text.start, "ax", %progbits
.global _start
.type _start, %function
_start:
    bl main
    bl exit
1:
    b 1b
