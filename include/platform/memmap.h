/* Physical memory map, high-half kernel mappings, and raw MMIO access. [supplied] */
#ifndef PLATFORM_MEMMAP_H
#define PLATFORM_MEMMAP_H

#include <stdint.h>

/* Physical addresses defined by the platform ABI. */
#define BOOT_ROM_BASE UINT32_C(0x00000000)
#define BOOT_ROM_SIZE UINT32_C(0x00010000)
#define SYSTEM_ROM_BASE UINT32_C(0x08000000)
#define SYSTEM_ROM_SIZE UINT32_C(0x01000000)
#define MMIO_BASE UINT32_C(0x10000000)          /* one 4 KiB page per device */
#define RAM_BASE UINT32_C(0x40000000)
#define RAM_SIZE UINT32_C(0x04000000)

/* Fixed high-half kernel virtual mappings installed at boot (leaving 0..0x7fffffff empty). */
#define DIRECT_MAP_BASE UINT32_C(0xc0000000)    /* RAM_BASE..RAM_BASE+RAM_SIZE (RWX) */
#define DIRECT_MAP_SIZE RAM_SIZE
#define SYSTEM_ROM_VBASE UINT32_C(0xc8000000)   /* SYSTEM_ROM_BASE..+SYSTEM_ROM_SIZE (RO, NX) */
#define MMIO_VBASE UINT32_C(0xf0000000)         /* MMIO_BASE..+64 KiB (RW, NX) */

/* Physical address of the bootstrap page directory (copied by HW5 as_create). */
#define BOOT_PAGE_DIR_PADDR UINT32_C(0x40010000)

#define MMIO_READ32(address) (*(volatile const uint32_t *)(uintptr_t)(address))
#define MMIO_WRITE32(address, value) \
    (*(volatile uint32_t *)(uintptr_t)(address) = (uint32_t)(value))

#endif
