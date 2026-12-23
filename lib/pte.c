/* PTE construction and inspection helpers [supplied]. See <kernel/vm.h>. */
#include <kernel/vm.h>

uint32_t pte_make(uint32_t pa, unsigned access, bool user) {
    uint32_t pte = (pa & PTE_PAGE_MASK) | PTE_VALID;
    if ((access & VM_READ) != 0u) {
        pte |= PTE_READABLE;
    }
    if ((access & VM_WRITE) != 0u) {
        pte |= PTE_WRITABLE;
    }
    if ((access & VM_EXEC) != 0u) {
        pte |= PTE_EXECUTABLE;
    }
    if (user) {
        pte |= PTE_USER;
    }
    return pte;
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
