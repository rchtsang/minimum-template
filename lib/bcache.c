/*
 * Write-back LRU block cache over BLOCK_UNIT_FS (unit 0) [supplied, HW7].
 * See <kernel/fs.h>.
 *
 * Maintains BCACHE_SLOTS (16) pinned 512-byte buffers (8 KiB total). Buffers
 * are 512-byte aligned to satisfy the block controller DMA alignment contract.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <kernel/fs.h>
#include <kernel/irq.h>
#include <kernel/panic.h>
#include <platform/block.h>
#include <platform/memory.h>
#include <uapi/errno.h>

#define BCACHE_SLOTS 16u

_Static_assert(FS_BLOCK_SIZE == BLOCK_SECTOR_SIZE, "fs block size matches sector size");

struct bcache_entry {
    bool valid;
    bool dirty;
    uint32_t block;
    uint32_t pins;
    uint32_t lru_stamp;
};

static uint8_t bcache_buf[BCACHE_SLOTS][FS_BLOCK_SIZE] __attribute__((aligned(512)));
static struct bcache_entry bcache_meta[BCACHE_SLOTS];
static uint32_t bcache_clock;

static int find_slot_locked(uint32_t block) {
    for (unsigned i = 0u; i < BCACHE_SLOTS; ++i) {
        if (bcache_meta[i].valid && bcache_meta[i].block == block) {
            return (int)i;
        }
    }
    return -1;
}

void *bcache_get(uint32_t block) {
    uint32_t state = irq_save();
    int hit = find_slot_locked(block);
    if (hit >= 0) {
        bcache_meta[hit].pins += 1u;
        bcache_meta[hit].lru_stamp = ++bcache_clock;
        irq_restore(state);
        return bcache_buf[hit];
    }

    /* Pick an invalid slot first, else the LRU unpinned slot. */
    int victim = -1;
    uint32_t oldest = UINT32_MAX;
    for (unsigned i = 0u; i < BCACHE_SLOTS; ++i) {
        if (!bcache_meta[i].valid) {
            victim = (int)i;
            break;
        }
        if (bcache_meta[i].pins == 0u && bcache_meta[i].lru_stamp <= oldest) {
            oldest = bcache_meta[i].lru_stamp;
            victim = (int)i;
        }
    }
    if (victim < 0) {
        irq_restore(state);
        return NULL;
    }

    if (bcache_meta[victim].valid && bcache_meta[victim].dirty) {
        uint32_t err = block_write(BLOCK_UNIT_FS, bcache_meta[victim].block, 1u,
                                   kva_to_pa(bcache_buf[victim]));
        if (err != BLOCK_ERROR_NONE) {
            irq_restore(state);
            return NULL;
        }
        bcache_meta[victim].dirty = false;
    }

    bcache_meta[victim].valid = false;
    uint32_t err = block_read(BLOCK_UNIT_FS, block, 1u, kva_to_pa(bcache_buf[victim]));
    if (err != BLOCK_ERROR_NONE) {
        irq_restore(state);
        return NULL;
    }

    bcache_meta[victim].valid = true;
    bcache_meta[victim].dirty = false;
    bcache_meta[victim].block = block;
    bcache_meta[victim].pins = 1u;
    bcache_meta[victim].lru_stamp = ++bcache_clock;
    irq_restore(state);
    return bcache_buf[victim];
}

void bcache_dirty(uint32_t block) {
    uint32_t state = irq_save();
    int idx = find_slot_locked(block);
    if (idx < 0) {
        irq_restore(state);
        panic("bcache_dirty: block not cached");
    }
    bcache_meta[idx].dirty = true;
    irq_restore(state);
}

void bcache_put(uint32_t block) {
    uint32_t state = irq_save();
    int idx = find_slot_locked(block);
    if (idx < 0 || bcache_meta[idx].pins == 0u) {
        irq_restore(state);
        panic("bcache_put: block not pinned");
    }
    bcache_meta[idx].pins -= 1u;
    irq_restore(state);
}

int bcache_flush(void) {
    uint32_t state = irq_save();
    for (unsigned i = 0u; i < BCACHE_SLOTS; ++i) {
        if (bcache_meta[i].valid && bcache_meta[i].dirty) {
            uint32_t err = block_write(BLOCK_UNIT_FS, bcache_meta[i].block, 1u,
                                       kva_to_pa(bcache_buf[i]));
            if (err != BLOCK_ERROR_NONE) {
                irq_restore(state);
                return -EIO;
            }
            bcache_meta[i].dirty = false;
        }
    }
    irq_restore(state);
    return 0;
}

int bcache_reset(void) {
    int rc = bcache_flush();
    if (rc != 0) {
        return rc;
    }
    uint32_t state = irq_save();
    for (unsigned i = 0u; i < BCACHE_SLOTS; ++i) {
        if (bcache_meta[i].valid && bcache_meta[i].pins == 0u) {
            bcache_meta[i].valid = false;
            bcache_meta[i].dirty = false;
        }
    }
    irq_restore(state);
    return 0;
}
