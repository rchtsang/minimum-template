/* Selftest driver for HW6 sbrk-lazy: checks lazy allocation and zero leaks. */
#include <kernel/frame.h>
#include <kernel/selftest.h>
#include <kernel/swap.h>
#include <kernel/vm.h>
#include <spawn.h>
#include <sys/wait.h>

void selftest(void) {
    /* Warm up kernel heap before checking frame counts. */
    void *warm = kmalloc(64);
    TEST_REQUIRE(warm != NULL, 0x01);
    kfree(warm);

    vm_set_frame_limit(0);
    struct vm_stats before, after;
    vm_get_stats(&before);
    size_t frames_before = frame_free_count();
    size_t swap_before = swap_free_count();

    pid_t p = spawn("sbrk_lazy", NULL);
    int st = -1;
    TEST_REQUIRE(p > 0, 0x02);
    TEST_REQUIRE(waitpid(p, &st, 0) == p, 0x03);
    TEST_REQUIRE(WIFEXITED(st) && WEXITSTATUS(st) == 0, 0x04);

    vm_get_stats(&after);
    uint32_t faults = after.faults - before.faults;
    /* sbrk_lazy touched 3 of 16 pages + sbrk_oob touched 1 page -> lazy (4..9). */
    TEST_REQUIRE(faults >= 4u && faults < 10u, 0x05);
    TEST_REQUIRE(frame_free_count() == frames_before, 0x06);
    TEST_REQUIRE(swap_free_count() == swap_before, 0x07);

    TEST_PASS(0x602);
}
