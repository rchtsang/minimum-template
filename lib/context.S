/* Kernel thread context switch [supplied]. See include/kernel/context.h. */
.syntax unified
.cpu cortex-a9
.arm
.text

/* void context_switch(struct context *from, struct context *to) */
.global context_switch
.type context_switch, %function
context_switch:
    stmia r0, {r4-r11, sp, lr}
    ldmia r1, {r4-r11, sp, lr}
    bx lr

/* First code a new context runs: r4 = entry, r5 = arg, r6 = on_return. */
.global context_start
.type context_start, %function
context_start:
    cpsie i
    mov r0, r5
    blx r4
    blx r6
1:  b 1b
