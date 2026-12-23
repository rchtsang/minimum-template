/*
 * Physical frame allocator and kernel heap [supplied]. See <kernel/frame.h>.
 *
 * Frame allocator: O(1) lazy initialization using a bump pointer over
 * [kva_to_pa(kstack_region_end()), RAM_BASE + RAM_SIZE) plus an intrusive LIFO
 * free list for returned frames. LIFO order mirrors real OS per-CPU page lists
 * (e.g. Linux), where recently freed DRAM frames stay warm in CPU caches.
 * Every frame_alloc() returns a zeroed 4 KiB frame.
 *
 * Kernel heap (kmalloc/kfree): next-fit block allocator backed by
 * frame_alloc(), with forward coalescing on kfree(). Using a roving pointer
 * (`heap_rover`) avoids accumulating small fragments at the head of the list.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <kernel/frame.h>
#include <kernel/irq.h>
#include <kernel/kstack.h>
#include <kernel/panic.h>
#include <platform/memmap.h>
#include <platform/memory.h>
#include <util/string.h>

/* ---- physical frame pool (LIFO freelist + lazy bump) ---- */

struct free_frame {
    struct free_frame *next;
};

static bool frame_initialized;
static uint32_t frame_pool_start;
static uint32_t frame_next_pa;
static uint32_t frame_pool_end;
static struct free_frame *frame_freelist;
static size_t frame_freelist_count;

static void frame_init_locked(void) {
    if (frame_initialized) {
        return;
    }
    uint32_t start = kva_to_pa(kstack_region_end());
    start = (start + FRAME_SIZE - 1u) & ~(FRAME_SIZE - 1u);
    frame_pool_start = start;
    frame_next_pa = start;
    frame_pool_end = RAM_BASE + RAM_SIZE;
    frame_freelist = NULL;
    frame_freelist_count = 0u;
    frame_initialized = true;
}

void *frame_alloc(void) {
    uint32_t state = irq_save();
    frame_init_locked();
    void *kva = NULL;
    if (frame_freelist != NULL) {
        struct free_frame *f = frame_freelist;
        frame_freelist = f->next;
        frame_freelist_count -= 1u;
        kva = f;
    } else if (frame_next_pa + FRAME_SIZE <= frame_pool_end) {
        uint32_t pa = frame_next_pa;
        frame_next_pa += FRAME_SIZE;
        kva = pa_to_kva(pa);
    }
    irq_restore(state);
    if (kva != NULL) {
        memset(kva, 0, FRAME_SIZE);
    }
    return kva;
}

void frame_free(void *kva) {
    if (kva == NULL) {
        return;
    }
    uint32_t pa = kva_to_pa(kva);
    uint32_t state = irq_save();
    frame_init_locked();
    if ((pa & (FRAME_SIZE - 1u)) != 0u || pa < frame_pool_start ||
        pa + FRAME_SIZE > frame_pool_end) {
        panic("frame_free: address outside frame pool");
    }
    struct free_frame *f = kva;
    f->next = frame_freelist;
    frame_freelist = f;
    frame_freelist_count += 1u;
    irq_restore(state);
}

size_t frame_free_count(void) {
    uint32_t state = irq_save();
    frame_init_locked();
    size_t unbumped = (size_t)((frame_pool_end - frame_next_pa) / FRAME_SIZE);
    size_t total = frame_freelist_count + unbumped;
    irq_restore(state);
    return total;
}

/* ---- kernel heap (next-fit kmalloc / kfree) ---- */

#define KMALLOC_MAGIC UINT32_C(0x4b4d414c)
#define KMALLOC_ALIGN 8u

struct heap_block {
    uint32_t magic;
    uint32_t size;          /* usable payload bytes */
    bool free;
    struct heap_block *next;
};

static struct heap_block *heap_head;
static struct heap_block *heap_rover;

static size_t align_up(size_t n) {
    return (n + KMALLOC_ALIGN - 1u) & ~(KMALLOC_ALIGN - 1u);
}

static struct heap_block *heap_next_wrap(struct heap_block *blk) {
    return blk->next != NULL ? blk->next : heap_head;
}

void *kmalloc(size_t size) {
    if (size == 0u) {
        return NULL;
    }
    size = align_up(size);
    if (size + sizeof(struct heap_block) > FRAME_SIZE) {
        return NULL;   /* single-frame cap; use frame_alloc() for >= 4 KiB */
    }

    uint32_t state = irq_save();
    if (heap_head != NULL) {
        struct heap_block *start = heap_rover != NULL ? heap_rover : heap_head;
        struct heap_block *cur = start;
        do {
            if (cur->free && cur->size >= size) {
                if (cur->size >= size + sizeof(struct heap_block) + KMALLOC_ALIGN) {
                    struct heap_block *split =
                        (struct heap_block *)((char *)(cur + 1) + size);
                    split->magic = KMALLOC_MAGIC;
                    split->size = (uint32_t)(cur->size - size - sizeof(struct heap_block));
                    split->free = true;
                    split->next = cur->next;
                    cur->size = (uint32_t)size;
                    cur->next = split;
                    heap_rover = split;
                } else {
                    heap_rover = heap_next_wrap(cur);
                }
                cur->free = false;
                irq_restore(state);
                return cur + 1;
            }
            cur = heap_next_wrap(cur);
        } while (cur != start);
    }
    irq_restore(state);

    /* Grow heap by one 4 KiB frame and point the rover at the new block. */
    void *page = frame_alloc();
    if (page == NULL) {
        return NULL;
    }
    struct heap_block *blk = page;
    blk->magic = KMALLOC_MAGIC;
    blk->size = (uint32_t)(FRAME_SIZE - sizeof(struct heap_block));
    blk->free = true;

    state = irq_save();
    blk->next = heap_head;
    heap_head = blk;
    heap_rover = blk;
    irq_restore(state);

    return kmalloc(size);
}

void kfree(void *ptr) {
    if (ptr == NULL) {
        return;
    }
    struct heap_block *blk = ((struct heap_block *)ptr) - 1;
    uint32_t state = irq_save();
    if (blk->magic != KMALLOC_MAGIC || blk->free) {
        panic("kfree: invalid or double free");
    }
    blk->free = true;
    /* Coalesce with the next block if physically adjacent in the same frame. */
    while (blk->next != NULL && blk->next->free &&
           (char *)(blk + 1) + blk->size == (char *)blk->next) {
        if (heap_rover == blk->next) {
            heap_rover = blk;
        }
        blk->size += (uint32_t)(sizeof(struct heap_block) + blk->next->size);
        blk->next = blk->next->next;
    }
    irq_restore(state);
}
