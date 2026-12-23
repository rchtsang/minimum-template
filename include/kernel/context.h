/*
 * Kernel thread contexts and switching. Since HW2. All [supplied].
 * Stacks come from <kernel/kstack.h>.
 *
 * Typical task startup and switch pattern:
 *
 * ```c
 * #include <kernel/irq.h>
 * #include <kernel/kstack.h>
 * #include <kernel/panic.h>
 *
 * static void task_entry(void *arg) { (void)arg; for (;;) {} }
 * static void on_return_panic(void) { panic("task returned"); }
 *
 * static void prepare_and_switch(struct context *prev, struct context *next) {
 *     void *top = kstack_alloc();
 *     context_init(next, top, task_entry, NULL, on_return_panic);
 *     uint32_t state = irq_save();
 *     context_switch(prev, next);
 *     irq_restore(state);
 * }
 * ```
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
