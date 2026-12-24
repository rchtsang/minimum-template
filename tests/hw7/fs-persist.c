/*
 * Selftest driver for HW7 fs-persist: writes files, flushes and drops the
 * entire block cache (bcache_reset), remounts from disk, and verifies contents.
 */
#include <kernel/fs.h>
#include <kernel/selftest.h>
#include <spawn.h>
#include <sys/wait.h>

void selftest(void) {
    pid_t p1 = spawn("fs_persist_write", NULL);
    int st = -1;
    TEST_REQUIRE(p1 > 0, 0x01);
    TEST_REQUIRE(waitpid(p1, &st, 0) == p1 && WIFEXITED(st) && WEXITSTATUS(st) == 0, 0x02);

    TEST_REQUIRE(bcache_reset() == 0, 0x03);
    TEST_REQUIRE(fs_mount() == 0, 0x04);

    pid_t p2 = spawn("fs_persist_read", NULL);
    st = -1;
    TEST_REQUIRE(p2 > 0, 0x05);
    TEST_REQUIRE(waitpid(p2, &st, 0) == p2 && WIFEXITED(st) && WEXITSTATUS(st) == 0, 0x06);

    TEST_PASS(0x705);
}
