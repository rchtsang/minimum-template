/*
 * Virtual address spaces, page tables (HW5), and demand paging / page
 * replacement (HW6).
 *
 * TWO-LEVEL PAGE TABLE LAYOUT (minemu MMU)
 * ----------------------------------------
 * A 32-bit virtual address splits into:
 *   - PDE index (top 10 bits):     va >> 22            (0..1023; 0..511 user, 512..1023 kernel)
 *   - PTE index (middle 10 bits):  (va >> 12) & 0x3ff  (0..1023; 4 KiB page per entry)
 *   - Page offset (low 12 bits):   va & 0xfff
 *
 * Each PDE holds `(l2_table_pa & PDE_PAGE_MASK) | PDE_VALID` (0 = unmapped).
 * Present and swapped-out PTEs are built/inspected with the supplied pte_* helpers:
 *
 * ```c run
 * uint32_t pte = pte_make(0x40123000u, VM_READ | VM_WRITE, true);
 * TEST_REQUIRE(pte_present(pte), 1);
 * TEST_REQUIRE(!pte_is_swapped(pte), 2);
 * TEST_REQUIRE(pte_frame(pte) == 0x40123000u, 3);
 * TEST_REQUIRE(pte_is_user(pte), 4);
 * TEST_REQUIRE(pte_access(pte) == (VM_READ | VM_WRITE), 5);
 * TEST_REQUIRE(!pte_present(0u) && !pte_is_swapped(0u), 6);
 *
 * uint32_t spte = pte_make_swap(17, VM_READ | VM_WRITE, true);
 * TEST_REQUIRE(!pte_present(spte) && pte_is_swapped(spte), 7);
 * TEST_REQUIRE(pte_swap_slot(spte) == 17, 8);
 * TEST_REQUIRE(pte_access(spte) == (VM_READ | VM_WRITE) && pte_is_user(spte), 9);
 * ```
 */
#ifndef KERNEL_VM_H
#define KERNEL_VM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <platform/mmu.h>

/* User virtual address space layout (entire lower half 0x00000000..0x7fffffff). */
#define USER_BASE            UINT32_C(0x00400000)
#define USER_HEAP_LIMIT      UINT32_C(0x70000000)
#define USER_LIMIT           UINT32_C(0x80000000)
#define USER_STACK_TOP       UINT32_C(0x7ffff000)
#define USER_STACK_PAGES     4u
/* Each user thread stack slot reserves USER_STACK_PAGES + 1 unmapped guard page. */
#define THREAD_STACK_STRIDE  ((USER_STACK_PAGES + 1u) * PAGE_SIZE)

/* Software PTE marker bit (inside PTE_SOFTWARE_MASK, valid only when PTE_VALID == 0). */
#define PTE_SWAPPED          UINT32_C(0x00000080)

enum vm_access {
    VM_READ  = 1,
    VM_WRITE = 2,
    VM_EXEC  = 4,
};

/*
 * Per-process virtual address space (refcounted for shared user pthreads).
 * The functions below are scaffolded in kernel/vm/aspace.c [student, HW5].
 */
struct address_space {
    uint32_t *page_dir;     /* KVA of 4 KiB L1 page directory */
    uint32_t page_dir_pa;   /* PA of L1 page directory (written to TTBR0) */
    unsigned refs;          /* reference count (1 per process; +1 per pthread) */
    uint32_t brk_base;      /* initial page-aligned program break (sbrk floor) */
    uint32_t brk;           /* current program break (lazy heap end, HW6) */
    uint8_t stack_slots;    /* bitmask of allocated user-thread stack slots (bit 0 = main) */
};

/* [student HW5, fill-in-the-blank in kernel/vm/aspace.c] */

/* Allocates a new address space (refs = 1): upper half copied from
   BOOT_PAGE_DIR_PADDR, lower half (0..511) empty. Returns NULL on OOM. */
struct address_space *as_create(void);

/* Frees all user data frames (and swap slots in HW6), L2 page tables, the L1
   page directory, and `as`. Caller must ensure TTBR0 != as->page_dir_pa. */
void as_destroy(struct address_space *as);

/* Increments / decrements `as->refs`; as_put() calls as_destroy() when refs hits 0. */
void as_get(struct address_space *as);
void as_put(struct address_space *as);

/* Eagerly clones every mapped (and swapped-out in HW6) user page of `as` (for fork). */
struct address_space *as_clone(const struct address_space *as);

/* Returns pointer to the L2 PTE for `va`. If the L2 table is missing and
   `create` is true, allocates and installs a zeroed L2 table; else returns NULL. */
uint32_t *as_walk(struct address_space *as, uint32_t va, bool create);

/* Maps page-aligned `va` -> `pa` with `access` (VM_READ/WRITE/EXEC) and `user`.
   Returns 0, -EINVAL if misaligned/bad flags, -EEXIST if already mapped, -ENOMEM on OOM. */
int as_map(struct address_space *as, uint32_t va, uint32_t pa,
           unsigned access, bool user);

/* Unmaps page-aligned `va` (does not free the backing frame). Returns 0 or -ENOENT. */
int as_unmap(struct address_space *as, uint32_t va);

/* Switches TTBR0 to `as->page_dir_pa` (or BOOT_PAGE_DIR_PADDR if NULL) + TLBIALL. */
void as_activate(struct address_space *as);

/* Loads packaged user module `name` from System ROM into `as`, maps the initial
   user stack page(s) in slot 0, initializes `as->brk_base`/`as->brk`, and writes
   the module entry VA to `*entry`. Returns 0, -ENOENT, -EINVAL, or -ENOMEM. */
int as_load_program(struct address_space *as, const char *name, uint32_t *entry);

/* ---- HW6: demand paging & page replacement [student, kernel/vm/pager.c] ---- */

/* Replacement policy. Clock (second-chance) is required and the default.
   Aging is optional; kernels without it return -EINVAL for VM_AGING. */
enum vm_policy {
    VM_CLOCK = 0,
    VM_AGING = 1,
};

struct vm_stats {
    uint32_t faults;        /* resolved user page faults (lazy zero-fill + swap-in) */
    uint32_t evictions;     /* resident pages selected for eviction */
    uint32_t swap_outs;     /* pages written to swap media */
    uint32_t swap_ins;      /* pages read back from swap media */
};

/* Resolves a user page fault in `as` at `va` for requested `access` (VM_READ,
   VM_WRITE, or VM_EXEC). Handles swapped-in pages, lazy sbrk() heap pages, and
   lazy user stack growth. Returns 0 if resolved, or -EFAULT / -ENOMEM on error. */
int vm_fault(struct address_space *as, uint32_t va, unsigned access);

/* Selects the page replacement policy. Returns 0 on success or -EINVAL. */
int vm_set_policy(enum vm_policy policy);

/* Caps the global number of resident evictable user pages (0 = unlimited).
   Used by tests to trigger replacement deterministically without exhausting RAM. */
void vm_set_frame_limit(size_t max_resident_pages);

/* Copies cumulative demand-paging counters into `*out`. */
void vm_get_stats(struct vm_stats *out);

/* Tracks / untracks a mapped evictable user page (va page-aligned) in the
   replacement pool. Call vm_untrack_page() before unmapping/freeing a tracked page,
   and vm_enforce_limit() after tracking newly loaded/cloned pages. */
int vm_track_page(struct address_space *as, uint32_t va);
void vm_untrack_page(struct address_space *as, uint32_t va);
int vm_enforce_limit(void);

/* ---- [supplied HW5/HW6 in lib/pte.c] PTE construction & inspection helpers ---- */
uint32_t pte_make(uint32_t pa, unsigned access, bool user);
bool pte_present(uint32_t pte);
uint32_t pte_frame(uint32_t pte);
unsigned pte_access(uint32_t pte);
bool pte_is_user(uint32_t pte);

bool pte_accessed(uint32_t pte);
bool pte_dirty(uint32_t pte);
uint32_t pte_clear_accessed(uint32_t pte);

uint32_t pte_make_swap(int slot, unsigned access, bool user);
bool pte_is_swapped(uint32_t pte);
int pte_swap_slot(uint32_t pte);

#endif
