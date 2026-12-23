/*
 * Demand paging, lazy stack/heap allocation, and Clock (second-chance) page
 * replacement (fill-in-the-blank student skeleton, HW6).
 *
 * Once released on hw6, this file belongs to you—edit freely; later homework
 * branches never modify it. See <kernel/vm.h>, <kernel/swap.h>, and
 * docs/contract.md for the full contract.
 *
 * BIG PICTURE
 * -----------
 * In HW5, every user page was allocated eagerly up front and stayed pinned in
 * RAM until process exit. In HW6, three things become demand-driven:
 *
 *   1. Lazy heap (`sbrk()`):
 *      Each process tracks its heap boundary `[as->brk_base, as->brk)`.
 *      Growing the heap via `sbrk(+n)` ONLY bumps `as->brk` (up to
 *      USER_HEAP_LIMIT) without allocating any physical frames. When user code
 *      (or `uaccess.c`) first touches an address in `[as->brk_base, as->brk)`,
 *      the CPU raises a translation fault, `abort_handler()` calls `vm_fault()`,
 *      and `vm_fault()` allocates a zeroed 4 KiB frame on demand.
 *      Shrinking via `sbrk(-n)` lowers `as->brk` (never below `as->brk_base`)
 *      and immediately frees any fully abandoned pages (both resident frames
 *      and swapped-out swap slots).
 *
 *   2. Lazy user stack growth:
 *      `as_load_program()` (and `task_pthread_create()`) only needs to pre-map
 *      the top 1 page of a stack slot (`[slot_top - PAGE_SIZE, slot_top)`).
 *      The remaining `USER_STACK_PAGES - 1` pages down to
 *      `slot_top - USER_STACK_PAGES * PAGE_SIZE` fault in lazily as the stack
 *      grows downward. The unmapped guard page below `slot_base` is NOT a
 *      valid stack address, so stack overflow still terminates with SIGSEGV.
 *
 *   3. Eviction & swap (Clock / second-chance):
 *      Every evictable resident user page (anonymous RW pages: `.data`/`.bss`,
 *      heap, stack; RO `.text`/`.rodata` remain pinned) is recorded in a
 *      circular list managed by this file. When `frame_limit > 0` and
 *      `resident_count >= frame_limit`, `evict_one()` advances a clock hand:
 *        - If `pte_accessed(*pte)` is true: clear `PTE_ACCESSED`, flush the TLB
 *          (`mmu_tlb_flush_all()` so hardware re-sets the bit on the next access),
 *          and advance the hand (second chance!).
 *        - If `pte_accessed(*pte)` is false: allocate a swap slot via
 *          `swap_alloc()`, write the frame with `swap_write()`, replace `*pte`
 *          with `pte_make_swap(slot, pte_access(*pte), true)`, flush the TLB,
 *          free the physical frame, and unlink the entry from the Clock list.
 *      On a later fault on that VA, `pte_is_swapped(*pte)` is true, so
 *      `vm_fault()` reads the page back with `swap_read()`, frees the swap
 *      slot with `swap_free()`, restores a present PTE, and tracks it again.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <kernel/frame.h>
#include <kernel/irq.h>
#include <kernel/panic.h>
#include <kernel/pthread.h>
#include <kernel/swap.h>
#include <kernel/vm.h>
#include <platform/memory.h>
#include <platform/mmu.h>
#include <uapi/errno.h>
#include <uapi/limits.h>
#include <util/list.h>
#include <util/string.h>

int vm_set_policy(enum vm_policy policy) {
    /*
     * Steps:
     *   - Accept VM_CLOCK (required default) and return 0.
     *   - Return -EINVAL for VM_AGING unless you implement the optional Aging
     *     extension (or for any unknown policy value).
     */
    (void)policy;
    panic("vm_set_policy: not implemented");
}

void vm_set_frame_limit(size_t max_resident_pages) {
    /*
     * Store `max_resident_pages` (0 = unlimited). Tests call this with a small
     * cap (e.g. 4 or 6) so eviction and swap round-trips happen deterministically.
     */
    (void)max_resident_pages;
    panic("vm_set_frame_limit: not implemented");
}

void vm_get_stats(struct vm_stats *out) {
    /* Copy cumulative { faults, evictions, swap_outs, swap_ins } into *out. */
    (void)out;
    panic("vm_get_stats: not implemented");
}

int vm_track_page(struct address_space *as, uint32_t va) {
    /*
     * Steps:
     *   1. Allocate a resident-page tracking node (via kmalloc()) recording
     *      `(as, page_aligned_va)` and link it into your circular Clock list.
     *   2. Increment `resident_count` and return 0 (or -ENOMEM on kmalloc OOM).
     */
    (void)as;
    (void)va;
    panic("vm_track_page: not implemented");
}

void vm_untrack_page(struct address_space *as, uint32_t va) {
    /*
     * Steps:
     *   1. Find the resident node matching `(as, page_aligned_va)` (if present).
     *   2. If the Clock hand currently points to that node, advance the hand
     *      first (or set it to NULL if it was the last node).
     *   3. Unlink the node, decrement `resident_count`, and kfree() the node.
     */
    (void)as;
    (void)va;
    panic("vm_untrack_page: not implemented");
}

int vm_enforce_limit(void) {
    /*
     * While `frame_limit > 0 && resident_count > frame_limit`, run your Clock
     * eviction helper to swap out cold pages until within budget. Return 0 on
     * success or a negative errno (-ENOSPC / -EIO) if eviction fails.
     */
    panic("vm_enforce_limit: not implemented");
}

int vm_fault(struct address_space *as, uint32_t va, unsigned access) {
    /*
     * Steps:
     *   1. Validate `as != NULL` and `va < USER_LIMIT` (else return -EFAULT).
     *      Compute `page_va = va & ~(PAGE_SIZE - 1u)`.
     *   2. Look up `pte = as_walk(as, page_va, false)`.
     *      If `pte != NULL && pte_present(*pte)`:
     *        The page is ALREADY mapped—so this was a permission fault (e.g.,
     *        write to read-only .rodata or execute on NX stack). Return -EFAULT.
     *   3. Case A — Swapped-out page (`pte != NULL && pte_is_swapped(*pte)`):
     *        a. Verify `(access & pte_access(*pte)) == access` (else -EFAULT).
     *        b. Evict if `frame_limit > 0 && resident_count >= frame_limit`.
     *        c. Allocate a frame with frame_alloc() (return -ENOMEM on OOM).
     *        d. Read page contents with swap_read(slot, frame), free the slot
     *           with swap_free(slot), install `*pte = pte_make(kva_to_pa(frame),
     *           saved_access, true)`, and flush TLB (mmu_tlb_flush_all()).
     *        e. Track `(as, page_va)` with vm_track_page(), increment
     *           `stats.faults` and `stats.swap_ins`, and return 0.
     *   4. Case B — Demand zero-fill heap or lazy stack:
     *        a. Reject execute faults (`(access & VM_EXEC) != 0` -> -EFAULT).
     *        b. Check whether `va` lies in a valid lazy region:
     *             - Heap: `va >= as->brk_base && va < as->brk`
     *             - Stack: for any bit `s` set in `as->stack_slots`
     *               (`0 <= s < PTHREADS_PER_PROC_MAX`),
     *               `slot_top = USER_STACK_TOP - s * THREAD_STACK_STRIDE`,
     *               `slot_base = slot_top - USER_STACK_PAGES * PAGE_SIZE`,
     *               `va >= slot_base && va < slot_top`.
     *           If neither matches, return -EFAULT.
     *        c. Evict if `frame_limit > 0 && resident_count >= frame_limit`.
     *        d. Allocate a zeroed frame with frame_alloc(), map it with
     *           `as_map(as, page_va, kva_to_pa(frame), VM_READ | VM_WRITE, true)`,
     *           flush TLB, track `(as, page_va)` with vm_track_page(),
     *           increment `stats.faults`, and return 0.
     */
    (void)as;
    (void)va;
    (void)access;
    panic("vm_fault: not implemented");
}
