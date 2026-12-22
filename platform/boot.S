/*
 * Platform bootstrap [supplied]. Implements the Boot ABI handoff: banked
 * stacks, bootstrap page tables (temporary identity bootstrap page, 64 MiB RAM
 * direct map at 0xc0000000, 16 MiB System ROM read-only map at 0xc8000000,
 * supervisor MMIO window at 0xf0000000), MMU on, VBAR, unmap the temporary
 * identity entry, then kernel_main() in the higher half with IRQs masked.
 */
.syntax unified
.cpu cortex-a9
.arm

.section .bootstrap.text, "ax", %progbits
.global _start
.type _start, %function
.extern vectors
.extern kernel_main
.extern platform_kernel_returned

_start:
    mov r8, r0
    cpsid if

    ldr r0, =__svc_stack_top_paddr
    msr cpsr_c, #0xd3
    mov sp, r0
    ldr r0, =__irq_stack_top_paddr
    msr cpsr_c, #0xd2
    mov sp, r0
    ldr r0, =__abt_stack_top_paddr
    msr cpsr_c, #0xd7
    mov sp, r0
    ldr r0, =__und_stack_top_paddr
    msr cpsr_c, #0xdb
    mov sp, r0
    msr cpsr_c, #0xd3

    bl bootstrap_map
    ldr r0, =0x40010000
    mcr p15, 0, r0, c2, c0, 0
    mov r0, #0
    mcr p15, 0, r0, c8, c7, 0
    mov r0, #1
    mcr p15, 0, r0, c1, c0, 0
    ldr r0, =vectors
    mcr p15, 0, r0, c12, c0, 0
    ldr r0, =bootstrap_high
    bx r0

/*
 * Every instruction here costs a virtual tick at every boot, and the tables
 * hold about 19,000 entries, so the fills store four entries per instruction
 * (stmia). r8 holds the boot-info pointer and must survive.
 */

/* Zeroes the 4 KiB table at \base. Clobbers r0, r1, r2, r5-r7. */
.macro ZERO_TABLE base
    ldr r0, =\base
    mov r1, #0
    mov r5, #0
    mov r6, #0
    mov r7, #0
    mov r2, #256
1:
    stmia r0!, {r1, r5, r6, r7}
    subs r2, r2, #1
    bne 1b
.endm

/*
 * Fills 1024 consecutive PTEs at r0 mapping consecutive pages, the first PTE
 * being r1. Leaves r0 just past the table and r1 as the next PTE.
 * Clobbers r2, r5-r7, r9.
 */
.macro FILL_TABLE
    add r5, r1, #0x1000
    add r6, r1, #0x2000
    add r7, r1, #0x3000
    mov r9, #0x4000
    mov r2, #256
2:
    stmia r0!, {r1, r5, r6, r7}
    add r1, r1, r9
    add r5, r5, r9
    add r6, r6, r9
    add r7, r7, r9
    subs r2, r2, #1
    bne 2b
.endm

bootstrap_map:
    /* Page directory at 0x40010000. */
    ZERO_TABLE 0x40010000

    /* Identity-map the bootstrap page range: table 0x40011000 for VA 0x40000000. */
    ldr r0, =0x40011000
    ldr r1, =0x4000001b
    FILL_TABLE
    ldr r0, =0x40010400
    ldr r1, =0x40011001
    str r1, [r0]

    /* 64 MiB RAM direct map at VA 0xc0000000: 16 tables from 0x40012000. */
    ldr r3, =0x40010c00
    ldr r0, =0x40012000
    ldr r1, =0x4000001b
    mov r4, #16
3:
    orr r10, r0, #1
    str r10, [r3], #4
    FILL_TABLE
    subs r4, r4, #1
    bne 3b

    /* 16 MiB System ROM read-only map at VA 0xc8000000: 4 tables from 0x40023000. */
    ldr r3, =0x40010c80
    ldr r0, =0x40023000
    ldr r1, =0x08000011
    mov r4, #4
4:
    orr r10, r0, #1
    str r10, [r3], #4
    FILL_TABLE
    subs r4, r4, #1
    bne 4b

    /* Map the implemented supervisor MMIO window at VA 0xf0000000, non-executable. */
    ZERO_TABLE 0x40022000
    ldr r0, =0x40022000
    ldr r1, =0x10000013
    mov r2, #16
6:
    str r1, [r0], #4
    add r1, r1, #4096
    subs r2, r2, #1
    bne 6b
    ldr r0, =0x40010f00
    ldr r1, =0x40022001
    str r1, [r0]
    bx lr

.section .text.startup, "ax", %progbits
.global bootstrap_high
.type bootstrap_high, %function
bootstrap_high:
    /* Drop the temporary low identity map so the entire lower half is empty. */
    ldr r0, =0xc0010400
    mov r1, #0
    str r1, [r0]
    mcr p15, 0, r1, c8, c7, 0

    msr cpsr_c, #0xd3
    ldr sp, =__svc_stack_top
    msr cpsr_c, #0xd2
    ldr sp, =__irq_stack_top
    msr cpsr_c, #0xd7
    ldr sp, =__abt_stack_top
    msr cpsr_c, #0xdb
    ldr sp, =__und_stack_top
    msr cpsr_c, #0xd3
    mov r0, r8
    bl kernel_main
    bl platform_kernel_returned
