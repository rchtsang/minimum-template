/*
 * Kernel stack pool. Since HW2. All [supplied] in lib/kstack.c.
 *
 * Each non-boot task owns one 8 KiB kernel stack allocated via kstack_alloc().
 * Important: never call kstack_free() on the stack you are currently executing
 * on! Free a zombie task's kernel stack from its reaper (e.g. task_waitpid()
 * or kthread_join()) after the task has switched away for good.
 */
#ifndef KERNEL_KSTACK_H
#define KERNEL_KSTACK_H

#include <stdint.h>

#define KSTACK_SIZE 8192u
#define KSTACK_COUNT 64u

/* Returns the top (highest address, 8-byte aligned) of a free 8 KiB stack,
   or NULL when all KSTACK_COUNT stacks are in use. Stacks are not zeroed. */
void *kstack_alloc(void);

/* Releases a stack previously returned by kstack_alloc(). Panics on invalid ptr. */
void kstack_free(void *stack_top);

/* First kernel VA past the stack pool; HW5 frame allocators start here. */
void *kstack_region_end(void);

#endif
