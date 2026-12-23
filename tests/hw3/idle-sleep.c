/*
 * Program-API test: idle thread runs cleanly when every task is blocked
 * (process 1 sleeping alone, then blocked in waitpid for a sleeping child).
 */
#include <kernel/program.h>
#include <kernel/selftest.h>
#include <spawn.h>
#include <sys/wait.h>
#include <test.h>

static int nap_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    return sleep_ticks(6) == 0 ? 0 : 1;
}
PROGRAM(nap, nap_main);

void selftest(void) {
    uint32_t t0 = ticks();
    USER_TEST_REQUIRE(sleep_ticks(6) == 0, 0x1);
    USER_TEST_REQUIRE(ticks() - t0 >= 6u, 0x2);

    pid_t child = spawn("nap", NULL);
    USER_TEST_REQUIRE(child > 0, 0x3);
    int status = -1;
    USER_TEST_REQUIRE(waitpid(child, &status, 0) == child && status == 0, 0x4);
    USER_TEST_REQUIRE(ticks() - t0 >= 12u, 0x5);
    USER_TEST_PASS(0x303);
}
