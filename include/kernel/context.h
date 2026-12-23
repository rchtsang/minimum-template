/*
 * Kernel thread contexts and switching. Since HW2. All [supplied].
 * Stacks come from <kernel/kstack.h>.
 *
 * Typical task startup and switch pattern:
 *   1. Allocate a stack: void *top = kstack_alloc();
 *   2. Initialize the new task's context:
 *        context_init(&t->context, top, task_entry, t, on_return_panic);
 *   3. To switch from `prev` to `next` (with IRQs masked):
 *        current = next;
 *        context_switch(&prev->context, &next->context);
 *      On the first switch to `next`, the CPU jumps to `task_entry(t)` with
 *      IRQs enabled. Later switches return directly inside context_switch()'s
 *      caller with IRQs still masked.
 */
#ifndef KERNEL_CONTEXT_H
#define KERNEL_CONTEXT_H

#include <stddef.h>
#include <stdint.h>

/* Callee-saved kernel state plus banked user SP/LR of a suspended thread. */
struct context {
    uint32_t r4_r11[8];
    uint32_t sp;
    uint32_t lr;
    uint32_t user_sp;
    uint32_t user_lr;
};

_Static_assert(offsetof(struct context, user_sp) == 40, "context user_sp offset");

/*
 * Saves the current thread's callee-saved registers (and banked user SP/LR)
 * into `from` and restores `to`. Returns when another switch later resumes
 * `from`. Always call with IRQs masked.
 */
void context_switch(struct context *from, struct context *to);

/*
 * Prepares `ctx` so the first context_switch() into it runs `entry(arg)` on
 * `stack_top` with IRQs enabled (cpsie i). If `entry` ever returns,
 * `on_return()` is called (e.g., a panic guard); `on_return` must not return.
 */
void context_init(struct context *ctx, void *stack_top, void (*entry)(void *),
                  void *arg, void (*on_return)(void));

#endif
