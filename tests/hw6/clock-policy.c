/*
 * Selftest driver for HW6 clock-policy: verifies VM_CLOCK policy API,
 * VM_AGING contract (0 or -EINVAL), and second-chance eviction efficiency.
 */
#include <kernel/frame.h>
#include <kernel/selftest.h>
#include <kernel/swap.h>
#include <kernel/vm.h>
#include <spawn.h>
#include <sys/wait.h>
#include <uapi/errno.h>

void selftest(void) {
    void *warm = kmalloc(64);
    TEST_REQUIRE(warm != NULL, 0x01);
    kfree(warm);

    TEST_REQUIRE(vm_set_policy(VM_CLOCK) == 0, 0x02);
    int aging_rc = vm_set_policy(VM_AGING);
    TEST_REQUIRE(aging_rc == 0 || aging_rc == -EINVAL, 0x03);
    TEST_REQUIRE(vm_set_policy((enum vm_policy)99) == -EINVAL, 0x04);
    TEST_REQUIRE(vm_set_policy(VM_CLOCK) == 0, 0x05);

    vm_set_frame_limit(5);
    struct vm_stats before, after;
    vm_get_stats(&before);
    size_t frames_before = frame_free_count();
    size_t swap_before = swap_free_count();

    pid_t p = spawn("clock_policy", NULL);
    int st = -1;
    TEST_REQUIRE(p > 0, 0x06);
    TEST_REQUIRE(waitpid(p, &st, 0) == p, 0x07);
    TEST_REQUIRE(WIFEXITED(st) && WEXITSTATUS(st) == 0, 0x08);

    vm_set_frame_limit(0);
    vm_get_stats(&after);

    uint32_t evictions = after.evictions - before.evictions;
    /*
     * 3 rounds * 6 cold pages = 18 cold touches; 2 hot + stack stay resident
     * in 5 frames under Clock (~16 evictions vs ~30+ under naive FIFO).
     */
    TEST_REQUIRE(evictions >= 10u && evictions <= 24u, 0x09);
    TEST_REQUIRE(frame_free_count() == frames_before, 0x0a);
    TEST_REQUIRE(swap_free_count() == swap_before, 0x0b);

    TEST_PASS(0x605);
}
