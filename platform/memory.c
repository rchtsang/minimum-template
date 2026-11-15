/* The kernel direct map [supplied]. See <platform/memory.h>. */
#include <kernel/panic.h>
#include <platform/memmap.h>
#include <platform/memory.h>

#define DIRECT_MAP_OFFSET (DIRECT_MAP_BASE - RAM_BASE)


void *pa_to_kva(uint32_t pa) {
    if (pa < RAM_BASE || pa - RAM_BASE >= RAM_SIZE) {
        panic("pa_to_kva: address outside RAM");
    }
    return (void *)(uintptr_t)(pa + DIRECT_MAP_OFFSET);
}

uint32_t kva_to_pa(const void *kva) {
    uint32_t va = (uint32_t)(uintptr_t)kva;
    if (va < DIRECT_MAP_BASE || va - DIRECT_MAP_BASE >= RAM_SIZE) {
        panic("kva_to_pa: address outside the kernel direct map");
    }
    return va - DIRECT_MAP_OFFSET;
}
