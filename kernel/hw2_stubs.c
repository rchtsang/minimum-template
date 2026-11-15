/*
 * Placeholders for the HW2 functions that supplied code calls, so the kernel
 * builds before you write them. Replace each one with your implementation
 * (anywhere under kernel/) and delete it from here; delete this file once it
 * is empty.
 */
#include <kernel/syscall.h>
#include <platform/memory.h>

long syscall_dispatch(long number, long a0, long a1, long a2, long a3) {
    (void)number;
    (void)a0;
    (void)a1;
    (void)a2;
    (void)a3;
    panic("syscall_dispatch: not implemented");
}
