/*
 * Program-API test: pipes (read, write, close, EOF, -EPIPE, direction checks,
 * and blocking backpressure on a transfer larger than the pipe buffer).
 */
#include <errno.h>
#include <kernel/program.h>
#include <kernel/selftest.h>
#include <pthread.h>
#include <spawn.h>
#include <sys/wait.h>
#include <test.h>
#include <unistd.h>
#include <util/string.h>

#define BIG_LEN 600

static int big_wfd;

static void *big_writer(void *arg) {
    (void)arg;
    static char payload[BIG_LEN];
    for (int i = 0; i < BIG_LEN; ++i) {
        payload[i] = (char)('A' + (i % 26));
    }
    ssize_t n = write(big_wfd, payload, BIG_LEN);
    close(big_wfd);
    return (void *)(uintptr_t)n;
}

static int pipe_basic_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    int fds[2];
    if (pipe(fds) != 0) {
        return 1;
    }

    /* Wrong direction must return -EBADF. */
    char tmp[8];
    if (write(fds[0], "x", 1) != -EBADF || read(fds[1], tmp, 1) != -EBADF) {
        return 2;
    }

    /* Small write + read + EOF when write end closes. */
    if (write(fds[1], "hello", 5) != 5) {
        return 3;
    }
    if (close(fds[1]) != 0) {
        return 4;
    }
    ssize_t got = read(fds[0], tmp, sizeof tmp);
    if (got != 5 || memcmp(tmp, "hello", 5) != 0) {
        return 5;
    }
    if (read(fds[0], tmp, sizeof tmp) != 0) {
        return 6;
    }
    if (close(fds[0]) != 0) {
        return 7;
    }

    /* Writing with no readers returns -EPIPE. */
    if (pipe(fds) != 0) {
        return 8;
    }
    close(fds[0]);
    if (write(fds[1], "z", 1) != -EPIPE) {
        return 9;
    }
    close(fds[1]);

    /* Blocking backpressure: write 600 bytes (> pipe capacity) from a pthread. */
    if (pipe(fds) != 0) {
        return 10;
    }
    big_wfd = fds[1];
    pthread_t writer;
    if (pthread_create(&writer, NULL, big_writer, NULL) != 0) {
        return 11;
    }
    char chunk[64];
    int total = 0;
    for (;;) {
        ssize_t n = read(fds[0], chunk, sizeof chunk);
        if (n < 0) {
            return 12;
        }
        if (n == 0) {
            break;
        }
        for (ssize_t i = 0; i < n; ++i) {
            if (chunk[i] != (char)('A' + ((total + i) % 26))) {
                return 13;
            }
        }
        total += (int)n;
    }
    void *wrv = NULL;
    if (pthread_join(writer, &wrv) != 0 || (ssize_t)(uintptr_t)wrv != BIG_LEN) {
        return 14;
    }
    close(fds[0]);
    if (total != BIG_LEN) {
        return 15;
    }
    return 0;
}
PROGRAM(pipe_basic_prog, pipe_basic_main);

void selftest(void) {
    pid_t p = spawn("pipe_basic_prog", NULL);
    int status = -1;
    USER_TEST_REQUIRE(p > 0, 0x1);
    USER_TEST_REQUIRE(waitpid(p, &status, 0) == p && status == 0, 0x2);
    USER_TEST_PASS(0x404);
}
