/*
 * Platform bootstrap [supplied]. Implements the Boot ABI handoff: banked
 * stacks, bootstrap page tables (identity bootstrap page, 64 MiB RAM direct
 * map at 0xc0000000, identity MMIO window), MMU on, VBAR, then kernel_main()
 * in the higher half with IRQs masked.
 */
.syntax unified
.cpu cortex-a9
.arm

.section .bootstrap.text, "ax", %progbits
.global minemu_bootstrap
.type minemu_bootstrap, %function
.extern minemu_vectors
.extern kernel_main
.extern platform_kernel_returned

minemu_bootstrap:
    mov r8, r0
    cpsid if

    ldr r0, =__minemu_svc_stack_top_paddr
    msr cpsr_c, #0xd3
    mov sp, r0
    ldr r0, =__minemu_irq_stack_top_paddr
    msr cpsr_c, #0xd2
    mov sp, r0
    ldr r0, =__minemu_abt_stack_top_paddr
    msr cpsr_c, #0xd7
    mov sp, r0
    ldr r0, =__minemu_und_stack_top_paddr
    msr cpsr_c, #0xdb
    mov sp, r0
    msr cpsr_c, #0xd3

    bl minemu_bootstrap_map
    ldr r0, =0x40010000
    mcr p15, 0, r0, c2, c0, 0
    mov r0, #0
    mcr p15, 0, r0, c8, c7, 0
    mov r0, #1
    mcr p15, 0, r0, c1, c0, 0
    ldr r0, =minemu_vectors
    mcr p15, 0, r0, c12, c0, 0
    ldr r0, =minemu_bootstrap_high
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

minemu_bootstrap_map:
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

    /* Identity-map the implemented supervisor MMIO window as non-executable. */
    ZERO_TABLE 0x40022000
    ldr r0, =0x40022000
    ldr r1, =0x10000013
    mov r2, #16
6:
    str r1, [r0], #4
    add r1, r1, #4096
    subs r2, r2, #1
    bne 6b
    ldr r0, =0x40010100
    ldr r1, =0x40022001
    str r1, [r0]
    bx lr

.section .text.startup, "ax", %progbits
.global minemu_bootstrap_high
.type minemu_bootstrap_high, %function
minemu_bootstrap_high:
    msr cpsr_c, #0xd3
    ldr sp, =__minemu_svc_stack_top
    msr cpsr_c, #0xd2
    ldr sp, =__minemu_irq_stack_top
    msr cpsr_c, #0xd7
    ldr sp, =__minemu_abt_stack_top
    msr cpsr_c, #0xdb
    ldr sp, =__minemu_und_stack_top
    msr cpsr_c, #0xd3
    mov r0, r8
    bl kernel_main
    bl platform_kernel_returned
