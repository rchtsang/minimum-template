/* Kernel stacks. Since HW2. All [supplied]. */
#ifndef KERNEL_KSTACK_H
#define KERNEL_KSTACK_H

#include <stdint.h>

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
