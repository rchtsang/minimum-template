/*
 * Program-API test: cooperative scheduling is first-in, first-out. Two
 * children each write their letter three times, yielding after each; process 1
 * writes "[" after both spawns (proving spawn does not switch) and "]" once
 * both have exited. Uses no shared memory so the same logic works in HW5+.
 */
#include <kernel/program.h>
#include <kernel/selftest.h>
#include <spawn.h>
#include <sys/wait.h>
#include <test.h>
#include <unistd.h>

static int record(int argc, char *argv[]) {
    (void)argc;
    for (int i = 0; i < 3; ++i) {
        write(1, argv[1], 1);
        yield();
    }
    return 0;
}
PROGRAM(record, record);

void selftest(void) {
    char *a[] = {"record", "A", NULL};
    char *b[] = {"record", "B", NULL};
    if (spawn("record", a) <= 0 || spawn("record", b) <= 0) {
        USER_TEST_FAIL(0x1);
        return;
    }
    write(1, "[", 1);   /* must appear before A/B: spawn must not switch yet */
    while (waitpid(-1, NULL, 0) > 0) {
    }
    write(1, "]\n", 2);
    USER_TEST_PASS(0x210);
}
