#ifndef PLATFORM_MMU_H
#define PLATFORM_MMU_H

#include <stdint.h>

#define PAGE_SIZE UINT32_C(4096)
#define PTE_VALID UINT32_C(1)
#define PTE_WRITABLE UINT32_C(2)
#define PTE_USER UINT32_C(4)
#define PTE_EXECUTABLE UINT32_C(8)
#define PTE_READABLE UINT32_C(16)
#define PTE_ACCESSED UINT32_C(32)
#define PTE_DIRTY UINT32_C(64)
#define PTE_SOFTWARE_MASK UINT32_C(0x00000f80)
#define PTE_PAGE_MASK UINT32_C(0xfffff000)
#define PDE_VALID UINT32_C(1)
#define PDE_PAGE_MASK UINT32_C(0xfffff000)
#define PDE_ALLOWED_MASK (PDE_VALID | PDE_PAGE_MASK)

#define FAULT_CAUSE_MASK UINT32_C(0xff)
#define FAULT_TRANSLATION UINT32_C(1)
#define FAULT_READ_PROTECTION UINT32_C(2)
#define FAULT_WRITE_PROTECTION UINT32_C(3)
#define FAULT_EXECUTE_PROTECTION UINT32_C(4)
#define FAULT_DEVICE_ACCESS UINT32_C(5)
#define FAULT_FROM_USER UINT32_C(0x00000100)
#define FAULT_IS_WRITE UINT32_C(0x00000200)
#define FAULT_IS_FETCH UINT32_C(0x00000400)

static inline void mmu_set_ttbr0(uint32_t address) {
    __asm__ volatile("mcr p15, 0, %0, c2, c0, 0" : : "r"(address) : "memory");
}

static inline void mmu_set_enabled(uint32_t enabled) {
    __asm__ volatile("mcr p15, 0, %0, c1, c0, 0" : : "r"(enabled & 1U) : "memory");
}

static inline void mmu_tlb_flush_all(void) {
    uint32_t ignored = 0;
    __asm__ volatile("mcr p15, 0, %0, c8, c7, 0" : : "r"(ignored) : "memory");
}

static inline void mmu_set_vbar(uint32_t address) {
    __asm__ volatile("mcr p15, 0, %0, c12, c0, 0" : : "r"(address) : "memory");
}

static inline uint32_t mmu_read_dfsr(void) {
    uint32_t value;
    __asm__ volatile("mrc p15, 0, %0, c5, c0, 0" : "=r"(value));
    return value;
}

static inline uint32_t mmu_read_dfar(void) {
    uint32_t value;
    __asm__ volatile("mrc p15, 0, %0, c6, c0, 0" : "=r"(value));
    return value;
}

#endif
