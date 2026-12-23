/* Selftest driver for HW5 user-isolation user module test. */
#include <kernel/selftest.h>
#include <spawn.h>
#include <sys/wait.h>
#include <test.h>

void selftest(void) {
    pid_t p = spawn("user_isolation", NULL);
    int status = -1;
    USER_TEST_REQUIRE(p > 0, 0x01);
    USER_TEST_REQUIRE(waitpid(p, &status, 0) == p, 0x02);
    USER_TEST_REQUIRE(WIFEXITED(status) && WEXITSTATUS(status) == 0, 0x03);
    USER_TEST_PASS(0x505);
}
