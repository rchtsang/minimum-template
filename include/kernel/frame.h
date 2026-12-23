/*
 * Physical page frames and kernel heap. Since HW5. All [supplied] in lib/frame.c.
 *
 * Physical frames are carved from RAM above the kernel stack pool
 * (kstack_region_end() .. RAM_BASE + RAM_SIZE). Every frame_alloc() returns a
 * 4 KiB-aligned, zero-filled kernel virtual address in the RAM direct map
 * (convert to physical address with kva_to_pa() for page-table entries).
 *
 * ```c run
 * #include <platform/memory.h>
 * size_t before = frame_free_count();
 * void *page = frame_alloc();
 * TEST_REQUIRE(page != NULL, 1);
 * TEST_REQUIRE((kva_to_pa(page) & (FRAME_SIZE - 1u)) == 0u, 2);
 * TEST_REQUIRE(((uint32_t *)page)[0] == 0u, 3);
 * TEST_REQUIRE(frame_free_count() == before - 1u, 4);
 * frame_free(page);
 * TEST_REQUIRE(frame_free_count() == before, 5);
 *
 * int *arr = kmalloc(16u * sizeof *arr);
 * TEST_REQUIRE(arr != NULL, 6);
 * arr[0] = 42;
 * arr[15] = 99;
 * TEST_REQUIRE(arr[0] == 42 && arr[15] == 99, 7);
 * kfree(arr);
 * ```
 */
#ifndef KERNEL_FRAME_H
#define KERNEL_FRAME_H

#include <stddef.h>
#include <stdint.h>

#define FRAME_SIZE 4096u

/* Returns a zeroed 4 KiB frame's kernel VA, or NULL if physical RAM is exhausted. */
void *frame_alloc(void);

/* Returns a frame previously obtained from frame_alloc() to the free pool. */
void frame_free(void *kva);

/* Returns the number of free 4 KiB frames currently available. */
size_t frame_free_count(void);

/* General-purpose kernel heap allocator (8-byte aligned). */
void *kmalloc(size_t size);
void kfree(void *ptr);

#endif
