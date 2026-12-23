/*
 * Program-API test: the console and trace system calls. write to fds 1 and 2
 * reaches UART0; other fds fail with -EBADF; read from fd 0 returns typed
 * input; USER_TEST_PASS/FAIL go through SYS_TRACE.
 */
#include <errno.h>
#include <kernel/selftest.h>
#include <test.h>
#include <unistd.h>

void selftest(void) {
    USER_TEST_REQUIRE(write(1, "out\n", 4) == 4, 0x1);
    USER_TEST_REQUIRE(write(2, "err\n", 4) == 4, 0x2);
    USER_TEST_REQUIRE(write(7, "bad\n", 4) == -EBADF, 0x3);
    USER_TEST_REQUIRE(read(7, (char[1]){0}, 1) == -EBADF, 0x4);
    char c = 0;
    USER_TEST_REQUIRE(read(0, &c, 1) == 1, 0x5);   /* the manifest types "z" */
    USER_TEST_REQUIRE(c == 'z', 0x6);
    USER_TEST_PASS(0x220);
}
