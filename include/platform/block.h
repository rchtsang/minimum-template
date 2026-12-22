/* Block device: registers and a synchronous driver. [supplied] */
#ifndef PLATFORM_BLOCK_H
#define PLATFORM_BLOCK_H

#include <stddef.h>
#include <stdint.h>

#include <platform/memmap.h>

#define BLOCK_BASE (MMIO_VBASE + UINT32_C(0x2000))

struct __attribute__((packed, aligned(4))) block_regs {
    uint32_t command;
    uint32_t lba;
    uint32_t sector_count;
    uint32_t dma_paddr;
    uint32_t status;
    uint32_t error;
    uint32_t ack;
    uint32_t control;
    uint32_t unit;
};

_Static_assert(sizeof(struct block_regs) == 36, "block register size");
_Static_assert(offsetof(struct block_regs, control) == 28, "block CONTROL offset");
_Static_assert(offsetof(struct block_regs, unit) == 32, "block UNIT offset");

#define BLOCK ((volatile struct block_regs *)(uintptr_t)BLOCK_BASE)

#define BLOCK_COMMAND_READ UINT32_C(1)
#define BLOCK_COMMAND_WRITE UINT32_C(2)
#define BLOCK_STATUS_BUSY UINT32_C(1)
#define BLOCK_STATUS_COMPLETE UINT32_C(2)
#define BLOCK_STATUS_ERROR UINT32_C(4)
#define BLOCK_CONTROL_IRQ_ENABLE UINT32_C(1)
#define BLOCK_ACK UINT32_C(1)
#define BLOCK_SECTOR_SIZE UINT32_C(512)
#define BLOCK_COMPLETION_TICKS UINT32_C(32)

#define BLOCK_ERROR_NONE UINT32_C(0)
#define BLOCK_ERROR_NO_MEDIA UINT32_C(1)
#define BLOCK_ERROR_BUSY UINT32_C(2)
#define BLOCK_ERROR_INVALID_COMMAND UINT32_C(3)
#define BLOCK_ERROR_INVALID_DMA UINT32_C(4)
#define BLOCK_ERROR_INVALID_LBA UINT32_C(5)
#define BLOCK_ERROR_DEFERRED_PERSISTENCE UINT32_C(6)
#define BLOCK_ERROR_INVALID_UNIT UINT32_C(7)

#define BLOCK_UNIT_FS UINT32_C(0)     /* filesystem media */
#define BLOCK_UNIT_SWAP UINT32_C(1)   /* swap media */

/*
 * Perform one synchronous transfer through the shared block controller.
 * sector_count is a nonzero count of 512-byte sectors. dma_paddr must be a
 * 512-byte-aligned physical RAM address covering the complete transfer.
 * Calls through this interface are serialized on the single CPU and return a
 * BLOCK_ERROR_* value after acknowledging completion.
 */
uint32_t block_read(uint32_t unit, uint32_t lba, uint32_t sector_count,
                           uint32_t dma_paddr);
uint32_t block_write(uint32_t unit, uint32_t lba, uint32_t sector_count,
                            uint32_t dma_paddr);

#endif
