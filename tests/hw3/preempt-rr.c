/*
 * Program-API test: preemptive round-robin scheduling. Two CPU-bound children
 * never call yield() or sleep_ticks(); each spins for 4 scheduler ticks (one
 * quantum) and writes its letter, repeating four times. Preemption must
 * interleave A and B rather than running one to completion first.
 */
#include <kernel/program.h>
#include <kernel/selftest.h>
#include <spawn.h>
#include <sys/wait.h>
#include <test.h>
#include <unistd.h>

static int spin_main(int argc, char *argv[]) {
    (void)argc;
    for (int turn = 0; turn < 4; ++turn) {
        uint32_t start = ticks();
        while (ticks() - start < 4u) {
        }
        write(1, argv[1], 1);
    }
    return 0;
}
PROGRAM(spin, spin_main);

void selftest(void) {
    char *a[] = {"spin", "A", NULL};
    char *b[] = {"spin", "B", NULL};
    pid_t pa = spawn("spin", a);
    pid_t pb = spawn("spin", b);
    if (pa <= 0 || pb <= 0) {
        USER_TEST_FAIL(0x1);
        return;
    }
    int sa = -1, sb = -1;
    USER_TEST_REQUIRE(waitpid(pa, &sa, 0) == pa && sa == 0, 0x2);
    USER_TEST_REQUIRE(waitpid(pb, &sb, 0) == pb && sb == 0, 0x3);
    write(1, "\n", 1);
    USER_TEST_PASS(0x301);
}
