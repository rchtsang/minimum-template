/*
 * Swap device on block unit 1 (BLOCK_UNIT_SWAP). Since HW6. All [supplied]
 * in lib/swap.c.
 *
 * Swap space is a 1 MiB backing store divided into SWAP_SLOTS (256) fixed
 * 4 KiB slots (8 sectors of 512 bytes each). The kernel allocates a slot on
 * eviction, writes the evicted 4 KiB physical frame to disk, records the slot
 * index in the non-present PTE (pte_make_swap), and later reads the page back
 * and frees the slot on swap-in.
 *
 * ```c run
 * size_t before = swap_free_count();
 * int slot = swap_alloc();
 * TEST_REQUIRE(slot >= 0 && (unsigned)slot < SWAP_SLOTS, 1);
 * TEST_REQUIRE(swap_free_count() == before - 1u, 2);
 * swap_free(slot);
 * TEST_REQUIRE(swap_free_count() == before, 3);
 * ```
 *
 * Typical eviction / reload sequence (requires block1_media attached):
 *
 * ```c compile
 * #include <kernel/frame.h>
 * static int swap_roundtrip_example(void *frame_kva) {
 *     int slot = swap_alloc();
 *     if (slot < 0) {
 *         return slot;
 *     }
 *     int rc = swap_write(slot, frame_kva);
 *     if (rc == 0) {
 *         rc = swap_read(slot, frame_kva);
 *     }
 *     swap_free(slot);
 *     return rc;
 * }
 * ```
 */
#ifndef KERNEL_SWAP_H
#define KERNEL_SWAP_H

#include <stddef.h>
#include <stdint.h>

#define SWAP_SLOT_SIZE 4096u
#define SWAP_SLOTS     256u     /* 1 MiB swap media */

/* Allocates a free swap slot index (0..SWAP_SLOTS-1), or returns -ENOSPC. */
int swap_alloc(void);

/* Releases a swap slot previously returned by swap_alloc(). */
void swap_free(int slot);

/* Returns the number of currently unallocated swap slots. */
size_t swap_free_count(void);

/* Writes / reads one 4 KiB page between `frame_kva` (page-aligned RAM KVA)
   and `slot` on BLOCK_UNIT_SWAP. Returns 0, -EINVAL, or -EIO. */
int swap_write(int slot, const void *frame_kva);
int swap_read(int slot, void *frame_kva);

#endif
