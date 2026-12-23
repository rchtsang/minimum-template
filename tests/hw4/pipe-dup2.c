/*
 * Program-API test: dup2() + spawn() fd inheritance.
 * Redirects stdout (fd 1) onto a pipe write end, spawns a child that writes to
 * stdout, closes the parent's write end, and reads the child's output to EOF.
 */
#include <errno.h>
#include <kernel/program.h>
#include <kernel/selftest.h>
#include <spawn.h>
#include <sys/wait.h>
#include <test.h>
#include <unistd.h>
#include <util/string.h>

static int child_writer_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    const char *msg = "piped-stdout\n";
    return write(1, msg, strlen(msg)) == (ssize_t)strlen(msg) ? 0 : 1;
}
PROGRAM(child_writer, child_writer_main);

static int pipe_dup2_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    if (dup2(99, 1) != -EBADF || dup2(1, -1) != -EBADF || dup2(1, 1) != 1) {
        return 1;
    }

    int fds[2];
    if (pipe(fds) != 0) {
        return 2;
    }
    /* Redirect stdout (fd 1) to pipe write end before spawning child. */
    if (dup2(fds[1], 1) != 1) {
        return 3;
    }
    close(fds[1]);

    pid_t child = spawn("child_writer", NULL);
    /* Close parent's copy of write end (fd 1) so child exit triggers EOF. */
    close(1);
    if (child <= 0) {
        return 4;
    }

    char buf[32];
    size_t got = 0;
    for (;;) {
        ssize_t n = read(fds[0], buf + got, sizeof buf - 1 - got);
        if (n < 0) {
            return 5;
        }
        if (n == 0) {
            break;
        }
        got += (size_t)n;
    }
    buf[got] = '\0';
    close(fds[0]);

    int status = -1;
    if (waitpid(child, &status, 0) != child || status != 0) {
        return 6;
    }
    if (strcmp(buf, "piped-stdout\n") != 0) {
        return 7;
    }
    return 0;
}
PROGRAM(pipe_dup2_prog, pipe_dup2_main);

void selftest(void) {
    pid_t p = spawn("pipe_dup2_prog", NULL);
    int status = -1;
    USER_TEST_REQUIRE(p > 0, 0x1);
    USER_TEST_REQUIRE(waitpid(p, &status, 0) == p && status == 0, 0x2);
    USER_TEST_PASS(0x405);
}
