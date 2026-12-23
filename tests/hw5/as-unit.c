/*
 * Kernel selftest: address space operations (as_create, as_map, as_walk,
 * as_unmap, as_clone, as_load_program, as_destroy) and frame leak check.
 */
#include <kernel/frame.h>
#include <kernel/selftest.h>
#include <kernel/vm.h>
#include <platform/memory.h>
#include <uapi/errno.h>
#include <util/string.h>

void selftest(void) {
    /* Warm up the kernel heap (kmalloc carves one 4 KiB frame on first use). */
    void *warm = kmalloc(sizeof(struct address_space));
    TEST_REQUIRE(warm != NULL, 0x00);
    kfree(warm);

    size_t frames_start = frame_free_count();

    struct address_space *as = as_create();
    TEST_REQUIRE(as != NULL, 0x01);
    TEST_REQUIRE(as->refs == 1, 0x02);

    /* Error cases for as_map / as_unmap / as_walk. */
    void *f1 = frame_alloc();
    TEST_REQUIRE(f1 != NULL, 0x03);
    uint32_t pa1 = kva_to_pa(f1);

    TEST_REQUIRE(as_map(as, USER_BASE + 1u, pa1, VM_READ, true) == -EINVAL, 0x04);
    TEST_REQUIRE(as_map(as, USER_LIMIT, pa1, VM_READ, true) == -EINVAL, 0x05);
    TEST_REQUIRE(as_map(as, USER_BASE, pa1, 0, true) == -EINVAL, 0x06);
    TEST_REQUIRE(as_unmap(as, USER_BASE) == -ENOENT, 0x07);
    TEST_REQUIRE(as_walk(as, USER_BASE, false) == NULL, 0x08);

    /* Map, inspect via as_walk, reject duplicate mapping. */
    TEST_REQUIRE(as_map(as, USER_BASE, pa1, VM_READ | VM_WRITE, true) == 0, 0x09);
    TEST_REQUIRE(as_map(as, USER_BASE, pa1, VM_READ, true) == -EEXIST, 0x0a);

    uint32_t *pte = as_walk(as, USER_BASE, false);
    TEST_REQUIRE(pte != NULL && pte_present(*pte), 0x0b);
    TEST_REQUIRE(pte_frame(*pte) == pa1, 0x0c);
    TEST_REQUIRE(pte_is_user(*pte), 0x0d);
    TEST_REQUIRE(pte_access(*pte) == (VM_READ | VM_WRITE), 0x0e);

    /* Write a pattern, clone, verify deep copy independence. */
    uint32_t *p1 = (uint32_t *)f1;
    p1[0] = 0x12345678u;
    p1[1023] = 0xabcdef01u;

    struct address_space *copy = as_clone(as);
    TEST_REQUIRE(copy != NULL, 0x10);
    uint32_t *cpte = as_walk(copy, USER_BASE, false);
    TEST_REQUIRE(cpte != NULL && pte_present(*cpte), 0x11);
    TEST_REQUIRE(pte_frame(*cpte) != pa1, 0x12);
    TEST_REQUIRE(pte_access(*cpte) == (VM_READ | VM_WRITE), 0x13);

    uint32_t *p2 = (uint32_t *)pa_to_kva(pte_frame(*cpte));
    TEST_REQUIRE(p2[0] == 0x12345678u && p2[1023] == 0xabcdef01u, 0x14);
    p2[0] = 0xdeadbeefu;
    TEST_REQUIRE(p1[0] == 0x12345678u, 0x15);

    /* Unmap does not free the backing frame; free it explicitly. */
    TEST_REQUIRE(as_unmap(as, USER_BASE) == 0, 0x16);
    TEST_REQUIRE(as_walk(as, USER_BASE, false) == NULL ||
                 !pte_present(*as_walk(as, USER_BASE, false)), 0x17);
    frame_free(f1);

    /* Destroy both address spaces and check for zero leaked frames. */
    as_put(as);
    as_put(copy);
    TEST_REQUIRE(frame_free_count() == frames_start, 0x18);

    /* Load the packaged "hello" user ELF module and verify mappings. */
    struct address_space *prog = as_create();
    TEST_REQUIRE(prog != NULL, 0x20);
    uint32_t entry = 0;
    TEST_REQUIRE(as_load_program(prog, "no-such-program", &entry) == -ENOENT, 0x21);
    TEST_REQUIRE(as_load_program(prog, "hello", &entry) == 0, 0x22);
    TEST_REQUIRE(entry == USER_BASE, 0x23);

    uint32_t *epte = as_walk(prog, entry, false);
    TEST_REQUIRE(epte != NULL && pte_present(*epte) && pte_is_user(*epte), 0x24);
    TEST_REQUIRE((pte_access(*epte) & (VM_READ | VM_EXEC)) == (VM_READ | VM_EXEC), 0x25);
    TEST_REQUIRE((pte_access(*epte) & VM_WRITE) == 0, 0x26);

    uint32_t *spte = as_walk(prog, USER_STACK_TOP - PAGE_SIZE, false);
    TEST_REQUIRE(spte != NULL && pte_present(*spte) && pte_is_user(*spte), 0x27);
    TEST_REQUIRE(pte_access(*spte) == (VM_READ | VM_WRITE), 0x28);
    TEST_REQUIRE(prog->brk_base >= USER_BASE + PAGE_SIZE &&
                 prog->brk == prog->brk_base, 0x29);

    as_put(prog);
    TEST_REQUIRE(frame_free_count() == frames_start, 0x2a);

    TEST_PASS(0x501);
}
