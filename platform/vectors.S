/*
 * Exception vectors and unified SVC-stack entry/exit paths [supplied].
 *
 * IRQ: the interrupted context (r0-r3, r12, lr_svc, return pc, cpsr) is saved
 * on the current SVC-mode stack, irq_handler() runs with IRQs masked, and then
 * sched_preempt_pending() (weak no-op until HW3) may switch tasks before
 * returning via rfeia.
 *
 * Synchronous exceptions (UND, SVC, Prefetch Abort, Data Abort): every path
 * transitions onto the current SVC-mode kernel stack, builds a complete
 * struct trap_frame (88 bytes), and calls its C handler (platform_exception,
 * svc_handler, or abort_handler). Returning from the handler resumes through
 * trap_return(). Because every exception runs on the task's own SVC kernel
 * stack, HW5 syscalls (fork/execv) and HW6 page faults (swap I/O) can safely
 * block, yield, or be preempted.
 */
.syntax unified
.cpu cortex-a9
.arm

.extern irq_handler
.extern sched_preempt_pending
.extern svc_handler
.extern abort_handler
.extern platform_exception
.extern platform_unexpected_reset

.section .vectors, "ax", %progbits
.global vectors
.type vectors, %function
vectors:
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
    and r1, sp, #4              @ realign to 8 bytes for the C calls
    sub sp, sp, r1
    push {r1, r2}
    bl irq_handler
    bl sched_preempt_pending    @ weak no-op until HW3; may context_switch
    pop {r1, r2}
    add sp, sp, r1
    pop {r0-r3, r12, lr}
    rfeia sp!

/*
 * Builds a struct trap_frame (88 bytes) on the current SVC stack and calls
 * `handler(struct trap_frame *)`. If `handler` returns, resumes via trap_return.
 */
.macro TRAP_ENTRY name, id, lr_adjust, fault_adjust, fault, handler
\name:
.if \lr_adjust
    sub lr, lr, #\lr_adjust
.endif
    srsdb sp!, #0x13            @ push {return_lr, spsr} onto SP_svc
    cps #0x13                   @ ensure SVC mode (IRQs remain masked)
    sub sp, sp, #80             @ 88-byte frame total (8 already pushed)
    stmia sp, {r0-r12}
    ldr r0, [sp, #80]           @ return_lr saved by srsdb
    ldr r1, [sp, #84]           @ spsr saved by srsdb
    str r0, [sp, #52]           @ frame->return_lr
    str r1, [sp, #56]           @ frame->spsr
    ldr r1, =\id
    str r1, [sp, #60]           @ frame->exception_id
.if \fault_adjust
    sub r0, r0, #\fault_adjust
.endif
    str r0, [sp, #64]           @ frame->fault_pc
.if \fault
    mrc p15, 0, r1, c5, c0, 0
    str r1, [sp, #68]           @ frame->dfsr
    mrc p15, 0, r1, c6, c0, 0
    str r1, [sp, #72]           @ frame->dfar
.else
    mov r1, #0
    str r1, [sp, #68]
    str r1, [sp, #72]
.endif
    add r1, sp, #76
    stmia r1, {sp, lr}^         @ frame->user_sp, frame->user_lr
    mov r1, #0
    str r1, [sp, #84]           @ frame->reserved
    mov r4, sp                  @ callee-saved pointer to struct trap_frame
    bic sp, sp, #7              @ 8-byte stack alignment for C ABI
    mov r0, r4
    bl \handler
    mov r0, r4
    b trap_return
.endm

TRAP_ENTRY platform_undefined_entry,      -4, 4, 0, 0, platform_exception
TRAP_ENTRY platform_svc_entry,            -3, 0, 4, 0, svc_handler
TRAP_ENTRY platform_prefetch_abort_entry, -2, 4, 0, 1, abort_handler
TRAP_ENTRY platform_data_abort_entry,     -1, 8, 0, 1, abort_handler

/* void trap_return(struct trap_frame *frame) __attribute__((noreturn)) */
.global trap_return
.type trap_return, %function
trap_return:
    cpsid i                     @ mask IRQs during frame restore
    mov sp, r0
    add r1, sp, #76
    ldmia r1, {sp, lr}^         @ restore banked user SP and LR
    nop                         @ ARMv7-A banked-register hazard barrier
    ldr r0, [sp, #52]           @ frame->return_lr (return PC)
    ldr r1, [sp, #56]           @ frame->spsr
    str r0, [sp, #80]           @ stage {PC, CPSR} at top of 88-byte frame
    str r1, [sp, #84]
    ldmia sp, {r0-r12}          @ restore r0..r12
    add sp, sp, #80             @ SP points to staged {PC, CPSR}
    rfeia sp!                   @ atomically restore PC & CPSR; SP = frame + 88
