/*
 * Program-API test: fd table lowest-free-slot allocation, close(), and
 * -EMFILE when all OPEN_MAX (16) descriptor slots are occupied.
 */
#include <errno.h>
#include <kernel/program.h>
#include <kernel/selftest.h>
#include <spawn.h>
#include <sys/wait.h>
#include <test.h>
#include <unistd.h>

static int fd_table_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    if (close(9) != -EBADF || close(-1) != -EBADF || close(OPEN_MAX) != -EBADF) {
        return 1;
    }

    /* fds 0, 1, 2 are open; first pipe gets 3 and 4. */
    int p1[2];
    if (pipe(p1) != 0 || p1[0] != 3 || p1[1] != 4) {
        return 2;
    }
    /* Closing 3 frees slot 3; next pipe gets 3 and 5. */
    if (close(3) != 0) {
        return 3;
    }
    int p2[2];
    if (pipe(p2) != 0 || p2[0] != 3 || p2[1] != 5) {
        return 4;
    }
    close(p1[1]);
    close(p2[0]);
    close(p2[1]);

    /* Fill remaining slots (3..15 = 13 slots -> 6 pipes = 12 fds, leaving 1 free). */
    int opened[12];
    int count = 0;
    for (int i = 0; i < 6; ++i) {
        int pair[2];
        if (pipe(pair) != 0) {
            return 10 + i;
        }
        opened[count++] = pair[0];
        opened[count++] = pair[1];
    }
    /* Only 1 slot remains (15); pipe() needs 2, so it must fail with -EMFILE
       without leaking slot 15! */
    int extra[2];
    if (pipe(extra) != -EMFILE) {
        return 20;
    }
    /* Verify slot 15 wasn't leaked by dup2(1, 15). */
    if (dup2(1, 15) != 15) {
        return 21;
    }
    close(15);
    for (int i = 0; i < count; ++i) {
        if (close(opened[i]) != 0) {
            return 30 + i;
        }
    }
    return 0;
}
PROGRAM(fd_table_prog, fd_table_main);

void selftest(void) {
    pid_t p = spawn("fd_table_prog", NULL);
    int status = -1;
    USER_TEST_REQUIRE(p > 0, 0x1);
    USER_TEST_REQUIRE(waitpid(p, &status, 0) == p && status == 0, 0x2);
    USER_TEST_PASS(0x406);
}
