/*
 * Exception vectors and entry paths [supplied].
 *
 * IRQ: the interrupted context (r0-r3, r12, lr, return pc, cpsr) is saved on
 * the current SVC-mode stack and irq_handler() runs in SVC mode with IRQs
 * masked. Because the frame lives on the interrupted thread's own kernel
 * stack, later homeworks can switch threads from inside irq_handler with an
 * ordinary context switch, and an IRQ taken from user mode lands on the
 * kernel stack too.
 *
 * Undefined instruction, SVC, and aborts: a full trap frame
 * (struct minemu_trap_frame) is saved on the mode's own stack and
 * platform_exception() reports it and panics. Later homeworks route SVC and
 * user faults to kernel handlers.
 */
.syntax unified
.cpu cortex-a9
.arm

.extern irq_handler
.extern platform_exception
.extern platform_unexpected_reset

.section .vectors, "ax", %progbits
.global minemu_vectors
.type minemu_vectors, %function
minemu_vectors:
    b platform_unexpected_reset
    b platform_undefined_entry
    b platform_svc_entry
    b platform_prefetch_abort_entry
    b platform_data_abort_entry
    .word 0
    b platform_irq_entry
    .word 0

.text

platform_irq_entry:
    sub lr, lr, #4
    srsdb sp!, #0x13            @ push return pc and cpsr onto the SVC stack
    cps #0x13
    push {r0-r3, r12, lr}       @ caller-saved registers and lr_svc
    and r1, sp, #4              @ realign to 8 bytes for the C call
    sub sp, sp, r1
    push {r1, r2}
    bl irq_handler
    pop {r1, r2}
    add sp, sp, r1
    pop {r0-r3, r12, lr}
    rfeia sp!

/*
 * Saves a struct minemu_trap_frame on the current mode's stack.
 * id: MINEMU_EXCEPTION_*; pc_offset: lr - faulting pc; fault: 1 to record DFSR/DFAR.
 */
.macro TRAP_ENTRY name, id, pc_offset, fault
\name:
    sub sp, sp, #88
    stmia sp, {r0-r12}
    str lr, [sp, #52]
    mrs r1, spsr
    str r1, [sp, #56]
    ldr r1, =\id
    str r1, [sp, #60]
    sub r1, lr, #\pc_offset
    str r1, [sp, #64]
.if \fault
    mrc p15, 0, r1, c5, c0, 0
    str r1, [sp, #68]
    mrc p15, 0, r1, c6, c0, 0
    str r1, [sp, #72]
.else
    mov r1, #0
    str r1, [sp, #68]
    str r1, [sp, #72]
.endif
    add r1, sp, #76
    stmia r1, {sp, lr}^
    mov r1, #0
    str r1, [sp, #84]
    mov r0, sp
    bl platform_exception       @ does not return
.endm

TRAP_ENTRY platform_undefined_entry, -4, 4, 0
TRAP_ENTRY platform_svc_entry, -3, 4, 0
TRAP_ENTRY platform_prefetch_abort_entry, -2, 4, 1
TRAP_ENTRY platform_data_abort_entry, -1, 8, 1
