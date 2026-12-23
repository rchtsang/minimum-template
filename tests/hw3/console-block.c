/*
 * Program-API test: blocking console read uses a wait queue. A reader waits
 * for late UART0 input while a worker sleeps and prints "W\n"; when "k"
 * arrives later, the reader wakes, prints "Rk\n", and exits cleanly.
 */
#include <kernel/program.h>
#include <kernel/selftest.h>
#include <spawn.h>
#include <sys/wait.h>
#include <test.h>
#include <unistd.h>

static int reader_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    char c = 0;
    if (read(0, &c, 1) != 1) {
        return 1;
    }
    char out[3] = {'R', c, '\n'};
    write(1, out, 3);
    return c == 'k' ? 0 : 2;
}
PROGRAM(reader, reader_main);

static int worker_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    sleep_ticks(5);
    write(1, "W\n", 2);
    return 0;
}
PROGRAM(worker, worker_main);

void selftest(void) {
    pid_t pr = spawn("reader", NULL);
    pid_t pw = spawn("worker", NULL);
    USER_TEST_REQUIRE(pr > 0 && pw > 0, 0x1);

    int sw = -1, sr = -1;
    USER_TEST_REQUIRE(waitpid(pw, &sw, 0) == pw && sw == 0, 0x2);
    USER_TEST_REQUIRE(waitpid(pr, &sr, 0) == pr && sr == 0, 0x3);
    USER_TEST_PASS(0x304);
}
