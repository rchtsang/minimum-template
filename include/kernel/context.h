/* Kernel thread contexts. Since HW2. All [supplied]. */
#ifndef KERNEL_CONTEXT_H
#define KERNEL_CONTEXT_H

#include <stdint.h>

/* Callee-saved state of a suspended kernel thread. */
struct context {
    uint32_t r4_r11[8];
    uint32_t sp;
    uint32_t lr;
};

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

/*
 * Fixed pool of KSTACK_COUNT kernel stacks of KSTACK_SIZE bytes, carved from
 * RAM just above the kernel image (it ends at kstack_region_end()). Stacks are
 * not zeroed.
 */
#define KSTACK_SIZE 8192u
#define KSTACK_COUNT 64u
void *kstack_alloc(void);       /* returns the stack top, or NULL when exhausted */
void kstack_free(void *stack_top);
/* First kernel address after the stack pool; later allocators start here. */
void *kstack_region_end(void);

#endif
