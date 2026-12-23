/* Selftest driver for HW6 stack-grow: verifies lazy stack faults and guard SIGSEGV. */
#include <kernel/frame.h>
#include <kernel/selftest.h>
#include <kernel/vm.h>
#include <spawn.h>
#include <sys/wait.h>

void selftest(void) {
    void *warm = kmalloc(64);
    TEST_REQUIRE(warm != NULL, 0x01);
    kfree(warm);

    vm_set_frame_limit(0);
    struct vm_stats before, after;
    vm_get_stats(&before);
    size_t frames_before = frame_free_count();

    pid_t p = spawn("stack_grow", NULL);
    int st = -1;
    TEST_REQUIRE(p > 0, 0x02);
    TEST_REQUIRE(waitpid(p, &st, 0) == p, 0x03);
    TEST_REQUIRE(WIFEXITED(st) && WEXITSTATUS(st) == 0, 0x04);

    vm_get_stats(&after);
    /* stack_grow (2-3 pages) + stack_overflow (3 pages before guard) >= 5 faults. */
    TEST_REQUIRE(after.faults - before.faults >= 5u, 0x05);
    TEST_REQUIRE(frame_free_count() == frames_before, 0x06);

    TEST_PASS(0x603);
}
