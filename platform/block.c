/* Synchronous block-device driver [supplied]. */
#include <platform/block.h>
#include <platform/mmio.h>

static uint32_t memu_block_transfer(uint32_t command, uint32_t unit, uint32_t lba,
                                      uint32_t sector_count, uint32_t dma_paddr) {
    uint32_t cpsr;
    __asm__ volatile("mrs %0, cpsr\ncpsid i" : "=r"(cpsr) : : "memory");

    MEMU_BLOCK->unit = unit;
    MEMU_BLOCK->lba = lba;
    MEMU_BLOCK->sector_count = sector_count;
    MEMU_BLOCK->dma_paddr = dma_paddr;
    MEMU_BLOCK->command = command;
    while ((MEMU_BLOCK->status & MEMU_BLOCK_STATUS_COMPLETE) == 0U) {
    }

    uint32_t status = MEMU_BLOCK->status;
    uint32_t error = (status & MEMU_BLOCK_STATUS_ERROR) != 0U
                         ? MEMU_BLOCK->error
                         : MEMU_BLOCK_ERROR_NONE;
    MEMU_BLOCK->ack = MEMU_BLOCK_ACK;
    if ((cpsr & UINT32_C(0x80)) == 0U) {
        __asm__ volatile("cpsie i" : : : "memory");
    }
    return error;
}

uint32_t memu_block_read(uint32_t unit, uint32_t lba, uint32_t sector_count,
                           uint32_t dma_paddr) {
    return memu_block_transfer(MEMU_BLOCK_COMMAND_READ, unit, lba, sector_count, dma_paddr);
}

uint32_t memu_block_write(uint32_t unit, uint32_t lba, uint32_t sector_count,
                            uint32_t dma_paddr) {
    return memu_block_transfer(MEMU_BLOCK_COMMAND_WRITE, unit, lba, sector_count, dma_paddr);
}
