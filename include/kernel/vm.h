/*
 * Virtual address spaces, page tables, and packaged user modules.
 * Since HW5; demand paging hooks arrive in HW6.
 *
 * TWO-LEVEL PAGE TABLE LAYOUT (minemu MMU)
 * ----------------------------------------
 * A 32-bit virtual address splits into:
 *   - PDE index (top 10 bits):     va >> 22            (0..1023; 0..511 user, 512..1023 kernel)
 *   - PTE index (middle 10 bits):  (va >> 12) & 0x3ff  (0..1023; 4 KiB page per entry)
 *   - Page offset (low 12 bits):   va & 0xfff
 *
 * Each PDE holds `(l2_table_pa & PDE_PAGE_MASK) | PDE_VALID` (0 = unmapped).
 * Each PTE is built/inspected with the supplied pte_* helpers:
 *
 * ```c run
 * uint32_t pte = pte_make(0x40123000u, VM_READ | VM_WRITE, true);
 * TEST_REQUIRE(pte_present(pte), 1);
 * TEST_REQUIRE(pte_frame(pte) == 0x40123000u, 2);
 * TEST_REQUIRE(pte_is_user(pte), 3);
 * TEST_REQUIRE(pte_access(pte) == (VM_READ | VM_WRITE), 4);
 * TEST_REQUIRE(!pte_present(0u), 5);
 * ```
 */
#ifndef KERNEL_VM_H
#define KERNEL_VM_H

#include <stdbool.h>
#include <stdint.h>

#include <platform/boot.h>
#include <platform/mmu.h>

/* User virtual address space layout (entire lower half 0x00000000..0x7fffffff). */
#define USER_BASE            UINT32_C(0x00400000)
#define USER_LIMIT           UINT32_C(0x80000000)
#define USER_STACK_TOP       UINT32_C(0x7ffff000)
#define USER_STACK_PAGES     4u
/* Each user thread stack slot reserves USER_STACK_PAGES + 1 unmapped guard page. */
#define THREAD_STACK_STRIDE  ((USER_STACK_PAGES + 1u) * PAGE_SIZE)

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
    uint32_t brk_base;      /* initial page-aligned program break (for HW6 sbrk) */
    uint32_t brk;           /* current program break (for HW6 sbrk) */
    uint8_t stack_slots;    /* bitmask of allocated user-thread stack slots (bit 0 = main) */
};

/* [student HW5, fill-in-the-blank in kernel/vm/aspace.c] */

/* Allocates a new address space (refs = 1): upper half copied from
   BOOT_PAGE_DIR_PADDR, lower half (0..511) empty. Returns NULL on OOM. */
struct address_space *as_create(void);

/* Frees all user data frames, L2 page tables, the L1 page directory, and `as`.
   Caller must ensure TTBR0 is not pointing at `as->page_dir_pa`. */
void as_destroy(struct address_space *as);

/* Increments / decrements `as->refs`; as_put() calls as_destroy() when refs hits 0. */
void as_get(struct address_space *as);
void as_put(struct address_space *as);

/* Eagerly clones every mapped user page of `as` into a new address space (for fork). */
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

/* Switches TTBR0 to `as->page_dir_pa` and flushes the TLB (TLBIALL). */
void as_activate(struct address_space *as);

/* Loads packaged user module `name` from System ROM into `as`, maps the main
   user stack (slot 0), initializes `as->brk_base`/`as->brk`, and writes the
   module entry VA to `*entry`. Returns 0, -ENOENT, -EINVAL, or -ENOMEM. */
int as_load_program(struct address_space *as, const char *name, uint32_t *entry);

/* [supplied HW5 in lib/pte.c] PTE construction and inspection helpers. */
uint32_t pte_make(uint32_t pa, unsigned access, bool user);
bool pte_present(uint32_t pte);
uint32_t pte_frame(uint32_t pte);
unsigned pte_access(uint32_t pte);
bool pte_is_user(uint32_t pte);

/* [supplied HW5 in lib/module.c] Packaged System ROM module-table lookup. */
const struct module_record *module_find(const char *name);
const struct module_segment *module_segment(const struct module_record *mod,
                                            uint32_t index);
const void *module_rom_ptr(uint32_t rom_offset);

#endif
