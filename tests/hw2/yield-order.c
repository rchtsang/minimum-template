/*
 * Selftest: cooperative scheduling is first-in, first-out. Two children each
 * record their letter three times, yielding after each; process 1 only waits.
 * spawn does not switch, so the children run in spawn order and alternate.
 */
#include <kernel/program.h>
#include <kernel/selftest.h>
#include <spawn.h>
#include <sys/wait.h>
#include <util/string.h>

static char order[8];
static int next;

static int record(int argc, char *argv[]) {
    (void)argc;
    for (int i = 0; i < 3; ++i) {
        order[next++] = argv[1][0];
        yield();
    }
    return 0;
}
PROGRAM(record, record);

void selftest(void) {
    char *a[] = {"record", "A", NULL};
    char *b[] = {"record", "B", NULL};
    if (spawn("record", a) <= 0 || spawn("record", b) <= 0) {
        TEST_FAIL(0x1);
        return;
    }
    TEST_REQUIRE(next == 0, 0x2);   /* spawn must not run the child yet */
    while (waitpid(-1, NULL, 0) > 0) {
    }
    order[next] = '\0';
    if (strcmp(order, "ABABAB") != 0) {
        TEST_FAIL(0x3);
        return;
    }
    TEST_PASS(0x210);
}
