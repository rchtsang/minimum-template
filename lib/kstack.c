/* Fixed pool of kernel stacks [supplied]. See <kernel/kstack.h>. */
#include <stddef.h>

#include <kernel/irq.h>
#include <kernel/kstack.h>
#include <kernel/panic.h>

/*
 * The pool lives above the kernel image instead of in .bss: the Boot ROM
 * clears .bss one word at a time, and half a megabyte of stacks would make
 * every boot take millions of instructions.
 */
extern uint8_t __kernel_end[];
#define STACKS ((uint8_t (*)[KSTACK_SIZE])__kernel_end)

static uint8_t in_use[KSTACK_COUNT];

void *kstack_region_end(void) {
    return STACKS[KSTACK_COUNT];
}

void *kstack_alloc(void) {
    uint32_t state = irq_save();
    for (unsigned i = 0; i < KSTACK_COUNT; ++i) {
        if (!in_use[i]) {
            in_use[i] = 1;
            irq_restore(state);
            return STACKS[i] + KSTACK_SIZE;
        }
    }
    irq_restore(state);
    return NULL;
}

void kstack_free(void *stack_top) {
    uint32_t state = irq_save();
    for (unsigned i = 0; i < KSTACK_COUNT; ++i) {
        if (stack_top == STACKS[i] + KSTACK_SIZE) {
            in_use[i] = 0;
            irq_restore(state);
            return;
        }
    }
    irq_restore(state);
    panic("kstack_free: not a kernel stack");
}
