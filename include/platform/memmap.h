/* Physical memory map and raw MMIO access. [supplied] */
#ifndef PLATFORM_MEMMAP_H
#define PLATFORM_MEMMAP_H

#include <stdint.h>

#define BOOT_ROM_BASE UINT32_C(0x00000000)
#define BOOT_ROM_SIZE UINT32_C(0x00010000)
#define SYSTEM_ROM_BASE UINT32_C(0x08000000)
#define SYSTEM_ROM_SIZE UINT32_C(0x01000000)
#define MMIO_BASE UINT32_C(0x10000000)          /* one 4 KiB page per device */
#define RAM_BASE UINT32_C(0x40000000)
#define RAM_SIZE UINT32_C(0x04000000)

/* The kernel's fixed direct map of all RAM (see <platform/memory.h>). */
#define DIRECT_MAP_BASE UINT32_C(0xc0000000)
#define DIRECT_MAP_SIZE RAM_SIZE

#define MMIO_READ32(address) (*(volatile const uint32_t *)(uintptr_t)(address))
#define MMIO_WRITE32(address, value) \
    (*(volatile uint32_t *)(uintptr_t)(address) = (uint32_t)(value))

#endif
