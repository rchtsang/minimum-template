/* Test programs for run-status. */
#include <kernel/program.h>
#include <kernel/selftest.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
#include <util/string.h>

static __attribute__((unused)) void say(const char *s) {
    write(1, s, strlen(s));
}

static int fail_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    return 3;
}

static int pass_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    return 0;
}

PROGRAM(fail, fail_main);
PROGRAM(pass, pass_main);

void selftest(void) {
}
