/*
 * Program-API test: sleep_ticks() and ticks(). Checks sleep_ticks(0), minimum
 * elapsed ticks, and that a shorter sleeper wakes before a longer sleeper.
 */
#include <kernel/program.h>
#include <kernel/selftest.h>
#include <spawn.h>
#include <sys/wait.h>
#include <test.h>
#include <unistd.h>

static uint32_t parse_u32(const char *s) {
    uint32_t v = 0;
    while (*s >= '0' && *s <= '9') {
        v = v * 10u + (uint32_t)(*s++ - '0');
    }
    return v;
}

static int sleeper_main(int argc, char *argv[]) {
    if (argc < 3) {
        return 1;
    }
    uint32_t n = parse_u32(argv[2]);
    uint32_t before = ticks();
    if (sleep_ticks(n) != 0) {
        return 2;
    }
    if (ticks() - before < n) {
        return 3;
    }
    write(1, argv[1], 1);
    return 0;
}
PROGRAM(sleeper, sleeper_main);

void selftest(void) {
    USER_TEST_REQUIRE(sleep_ticks(0) == 0, 0x1);

    uint32_t t0 = ticks();
    USER_TEST_REQUIRE(sleep_ticks(8) == 0, 0x2);
    USER_TEST_REQUIRE(ticks() - t0 >= 8u, 0x3);

    char *long_arg[] = {"sleeper", "L", "14", NULL};
    char *short_arg[] = {"sleeper", "S", "4", NULL};
    pid_t pl = spawn("sleeper", long_arg);
    pid_t ps = spawn("sleeper", short_arg);
    USER_TEST_REQUIRE(pl > 0 && ps > 0, 0x4);

    int sl = -1, ss = -1;
    USER_TEST_REQUIRE(waitpid(pl, &sl, 0) == pl && sl == 0, 0x5);
    USER_TEST_REQUIRE(waitpid(ps, &ss, 0) == ps && ss == 0, 0x6);
    write(1, "\n", 1);
    USER_TEST_PASS(0x302);
}
