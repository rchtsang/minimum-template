/* PTE construction and inspection helpers [supplied]. See <kernel/vm.h>. */
#include <kernel/vm.h>

static uint32_t encode_perms(unsigned access, bool user) {
    uint32_t bits = 0u;
    if ((access & VM_READ) != 0u) {
        bits |= PTE_READABLE;
    }
    if ((access & VM_WRITE) != 0u) {
        bits |= PTE_WRITABLE;
    }
    if ((access & VM_EXEC) != 0u) {
        bits |= PTE_EXECUTABLE;
    }
    if (user) {
        bits |= PTE_USER;
    }
    return bits;
}

uint32_t pte_make(uint32_t pa, unsigned access, bool user) {
    return (pa & PTE_PAGE_MASK) | PTE_VALID | encode_perms(access, user);
}

bool pte_present(uint32_t pte) {
    return (pte & PTE_VALID) != 0u;
}

uint32_t pte_frame(uint32_t pte) {
    return pte & PTE_PAGE_MASK;
}

unsigned pte_access(uint32_t pte) {
    unsigned access = 0u;
    if ((pte & PTE_READABLE) != 0u) {
        access |= VM_READ;
    }
    if ((pte & PTE_WRITABLE) != 0u) {
        access |= VM_WRITE;
    }
    if ((pte & PTE_EXECUTABLE) != 0u) {
        access |= VM_EXEC;
    }
    return access;
}

bool pte_is_user(uint32_t pte) {
    return (pte & PTE_USER) != 0u;
}

bool pte_accessed(uint32_t pte) {
    return (pte & PTE_ACCESSED) != 0u;
}

bool pte_dirty(uint32_t pte) {
    return (pte & PTE_DIRTY) != 0u;
}

uint32_t pte_clear_accessed(uint32_t pte) {
    return pte & ~PTE_ACCESSED;
}

uint32_t pte_make_swap(int slot, unsigned access, bool user) {
    return PTE_SWAPPED | (((uint32_t)slot & UINT32_C(0xff)) << 12) |
           encode_perms(access, user);
}

bool pte_is_swapped(uint32_t pte) {
    return !pte_present(pte) && ((pte & PTE_SWAPPED) != 0u);
}

int pte_swap_slot(uint32_t pte) {
    return (int)((pte >> 12) & UINT32_C(0xff));
}
