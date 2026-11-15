/* Synchronous block-device driver [supplied]. */
#include <platform/block.h>

static uint32_t block_transfer(uint32_t command, uint32_t unit, uint32_t lba,
                                      uint32_t sector_count, uint32_t dma_paddr) {
    uint32_t cpsr;
    __asm__ volatile("mrs %0, cpsr\ncpsid i" : "=r"(cpsr) : : "memory");

    BLOCK->unit = unit;
    BLOCK->lba = lba;
    BLOCK->sector_count = sector_count;
    BLOCK->dma_paddr = dma_paddr;
    BLOCK->command = command;
    while ((BLOCK->status & BLOCK_STATUS_COMPLETE) == 0U) {
    }

    uint32_t status = BLOCK->status;
    uint32_t error = (status & BLOCK_STATUS_ERROR) != 0U
                         ? BLOCK->error
                         : BLOCK_ERROR_NONE;
    BLOCK->ack = BLOCK_ACK;
    if ((cpsr & UINT32_C(0x80)) == 0U) {
        __asm__ volatile("cpsie i" : : : "memory");
    }
    return error;
}

uint32_t block_read(uint32_t unit, uint32_t lba, uint32_t sector_count,
                           uint32_t dma_paddr) {
    return block_transfer(BLOCK_COMMAND_READ, unit, lba, sector_count, dma_paddr);
}

uint32_t block_write(uint32_t unit, uint32_t lba, uint32_t sector_count,
                            uint32_t dma_paddr) {
    return block_transfer(BLOCK_COMMAND_WRITE, unit, lba, sector_count, dma_paddr);
}
