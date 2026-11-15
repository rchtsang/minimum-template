/* Fixed pool of kernel stacks [supplied]. See include/kernel/context.h. */
#include <stddef.h>

#include <kernel/context.h>
#include <kernel/irq.h>
#include <platform/memory.h>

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

void context_start(void);

void context_init(struct context *ctx, void *stack_top, void (*entry)(void *),
                  void *arg, void (*on_return)(void)) {
    for (unsigned i = 0; i < 8; ++i) {
        ctx->r4_r11[i] = 0;
    }
    ctx->r4_r11[0] = (uint32_t)(uintptr_t)entry;
    ctx->r4_r11[1] = (uint32_t)(uintptr_t)arg;
    ctx->r4_r11[2] = (uint32_t)(uintptr_t)on_return;
    ctx->sp = (uint32_t)(uintptr_t)stack_top & ~UINT32_C(7);
    ctx->lr = (uint32_t)(uintptr_t)context_start;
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
    for (unsigned i = 0; i < KSTACK_COUNT; ++i) {
        if (stack_top == STACKS[i] + KSTACK_SIZE) {
            in_use[i] = 0;
            return;
        }
    }
    panic("kstack_free: not a kernel stack");
}
