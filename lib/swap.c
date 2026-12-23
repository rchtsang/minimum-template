/*
 * Swap-slot allocator and synchronous block-unit-1 I/O [supplied, HW6].
 * See <kernel/swap.h>.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <kernel/irq.h>
#include <kernel/panic.h>
#include <kernel/swap.h>
#include <platform/block.h>
#include <platform/memory.h>
#include <uapi/errno.h>

#define SWAP_SECTORS_PER_SLOT (SWAP_SLOT_SIZE / BLOCK_SECTOR_SIZE)
#define SWAP_WORDS            (SWAP_SLOTS / 32u)

_Static_assert(SWAP_SLOT_SIZE % BLOCK_SECTOR_SIZE == 0u, "swap slot sector multiple");
_Static_assert(SWAP_SLOTS % 32u == 0u, "swap bitmap word alignment");

static uint32_t swap_bitmap[SWAP_WORDS];
static size_t swap_used_count;

static bool slot_valid(int slot) {
    return slot >= 0 && (unsigned)slot < SWAP_SLOTS;
}

int swap_alloc(void) {
    uint32_t state = irq_save();
    for (unsigned w = 0u; w < SWAP_WORDS; ++w) {
        if (swap_bitmap[w] == UINT32_C(0xffffffff)) {
            continue;
        }
        for (unsigned b = 0u; b < 32u; ++b) {
            uint32_t mask = UINT32_C(1) << b;
            if ((swap_bitmap[w] & mask) == 0u) {
                swap_bitmap[w] |= mask;
                swap_used_count += 1u;
                irq_restore(state);
                return (int)(w * 32u + b);
            }
        }
    }
    irq_restore(state);
    return -ENOSPC;
}

void swap_free(int slot) {
    if (!slot_valid(slot)) {
        panic("swap_free: invalid slot");
    }
    unsigned u = (unsigned)slot;
    uint32_t mask = UINT32_C(1) << (u & 31u);
    uint32_t state = irq_save();
    if ((swap_bitmap[u >> 5] & mask) == 0u) {
        irq_restore(state);
        panic("swap_free: double free");
    }
    swap_bitmap[u >> 5] &= ~mask;
    swap_used_count -= 1u;
    irq_restore(state);
}

size_t swap_free_count(void) {
    uint32_t state = irq_save();
    size_t free_slots = SWAP_SLOTS - swap_used_count;
    irq_restore(state);
    return free_slots;
}

int swap_write(int slot, const void *frame_kva) {
    if (!slot_valid(slot) || frame_kva == NULL) {
        return -EINVAL;
    }
    uint32_t pa = kva_to_pa(frame_kva);
    if ((pa & (SWAP_SLOT_SIZE - 1u)) != 0u) {
        return -EINVAL;
    }
    uint32_t lba = (uint32_t)slot * SWAP_SECTORS_PER_SLOT;
    uint32_t err = block_write(BLOCK_UNIT_SWAP, lba, SWAP_SECTORS_PER_SLOT, pa);
    return err == BLOCK_ERROR_NONE ? 0 : -EIO;
}

int swap_read(int slot, void *frame_kva) {
    if (!slot_valid(slot) || frame_kva == NULL) {
        return -EINVAL;
    }
    uint32_t pa = kva_to_pa(frame_kva);
    if ((pa & (SWAP_SLOT_SIZE - 1u)) != 0u) {
        return -EINVAL;
    }
    uint32_t lba = (uint32_t)slot * SWAP_SECTORS_PER_SLOT;
    uint32_t err = block_read(BLOCK_UNIT_SWAP, lba, SWAP_SECTORS_PER_SLOT, pa);
    return err == BLOCK_ERROR_NONE ? 0 : -EIO;
}
