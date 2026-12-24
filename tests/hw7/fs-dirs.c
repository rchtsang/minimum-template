/* Selftest driver for HW7 fs-dirs. */
#include <kernel/selftest.h>
#include <spawn.h>
#include <sys/wait.h>
#include <test.h>

void selftest(void) {
    pid_t p = spawn("fs_dirs", NULL);
    int st = -1;
    USER_TEST_REQUIRE(p > 0, 0x01);
    USER_TEST_REQUIRE(waitpid(p, &st, 0) == p, 0x02);
    USER_TEST_REQUIRE(WIFEXITED(st) && WEXITSTATUS(st) == 0, 0x03);
    USER_TEST_PASS(0x704);
}
