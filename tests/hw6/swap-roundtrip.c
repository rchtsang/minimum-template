/* Selftest driver for HW6 swap-roundtrip: verifies swap I/O and zero leaks. */
#include <kernel/frame.h>
#include <kernel/selftest.h>
#include <kernel/swap.h>
#include <kernel/vm.h>
#include <spawn.h>
#include <sys/wait.h>

void selftest(void) {
    void *warm = kmalloc(64);
    TEST_REQUIRE(warm != NULL, 0x01);
    kfree(warm);

    vm_set_policy(VM_CLOCK);
    vm_set_frame_limit(4);

    struct vm_stats before, after;
    vm_get_stats(&before);
    size_t frames_before = frame_free_count();
    size_t swap_before = swap_free_count();

    pid_t p = spawn("swap_roundtrip", NULL);
    int st = -1;
    TEST_REQUIRE(p > 0, 0x02);
    TEST_REQUIRE(waitpid(p, &st, 0) == p, 0x03);
    TEST_REQUIRE(WIFEXITED(st) && WEXITSTATUS(st) == 0, 0x04);

    vm_set_frame_limit(0);
    vm_get_stats(&after);

    TEST_REQUIRE(after.evictions - before.evictions >= 8u, 0x05);
    TEST_REQUIRE(after.swap_outs - before.swap_outs >= 8u, 0x06);
    TEST_REQUIRE(after.swap_ins - before.swap_ins >= 8u, 0x07);
    TEST_REQUIRE(frame_free_count() == frames_before, 0x08);
    TEST_REQUIRE(swap_free_count() == swap_before, 0x09);

    TEST_PASS(0x604);
}
