/* Kernel thread contexts. Since HW2. All [supplied]. Stacks: <kernel/kstack.h>. */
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
 * Saves the current thread's callee-saved registers into `from` and resumes
 * `to`. Returns when something later switches back to `from`.
 */
void context_switch(struct context *from, struct context *to);

/*
 * Prepares `ctx` so that the first switch to it calls entry(arg) on the given
 * stack with IRQs enabled. If entry returns, on_return() is called (e.g. a
 * process-exit function); on_return must not return.
 */
void context_init(struct context *ctx, void *stack_top, void (*entry)(void *),
                  void *arg, void (*on_return)(void));

#endif
