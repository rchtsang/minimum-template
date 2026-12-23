/*
 * Kernel selftest: supplied swap-slot allocator and block-unit-1 swap I/O,
 * plus swap PTE encoding helpers.
 */
#include <kernel/frame.h>
#include <kernel/selftest.h>
#include <kernel/swap.h>
#include <kernel/vm.h>
#include <util/string.h>

void selftest(void) {
    size_t swap_start = swap_free_count();
    TEST_REQUIRE(swap_start == SWAP_SLOTS, 0x01);

    void *f1 = frame_alloc();
    void *f2 = frame_alloc();
    TEST_REQUIRE(f1 != NULL && f2 != NULL, 0x02);

    int s1 = swap_alloc();
    int s2 = swap_alloc();
    TEST_REQUIRE(s1 >= 0 && s2 >= 0 && s1 != s2, 0x03);
    TEST_REQUIRE(swap_free_count() == swap_start - 2u, 0x04);

    uint32_t *w1 = f1;
    uint32_t *w2 = f2;
    for (unsigned i = 0u; i < 1024u; ++i) {
        w1[i] = 0x10000000u + i;
        w2[i] = 0x20000000u + (i ^ 0x5au);
    }

    TEST_REQUIRE(swap_write(s1, f1) == 0, 0x05);
    TEST_REQUIRE(swap_write(s2, f2) == 0, 0x06);

    memset(f1, 0, FRAME_SIZE);
    memset(f2, 0, FRAME_SIZE);

    /* Read back into swapped buffers to verify slot independence. */
    TEST_REQUIRE(swap_read(s2, f1) == 0, 0x07);
    TEST_REQUIRE(swap_read(s1, f2) == 0, 0x08);

    for (unsigned i = 0u; i < 1024u; ++i) {
        TEST_REQUIRE(w1[i] == (0x20000000u + (i ^ 0x5au)), 0x09);
        TEST_REQUIRE(w2[i] == (0x10000000u + i), 0x0a);
    }

    uint32_t pte = pte_make_swap(s2, VM_READ | VM_WRITE, true);
    TEST_REQUIRE(!pte_present(pte) && pte_is_swapped(pte), 0x0b);
    TEST_REQUIRE(pte_swap_slot(pte) == s2, 0x0c);
    TEST_REQUIRE(pte_access(pte) == (VM_READ | VM_WRITE) && pte_is_user(pte), 0x0d);

    swap_free(s1);
    swap_free(s2);
    frame_free(f1);
    frame_free(f2);
    TEST_REQUIRE(swap_free_count() == swap_start, 0x0e);

    TEST_PASS(0x601);
}
