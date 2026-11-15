/* Test program for run-hello. */
#include <kernel/program.h>
#include <kernel/selftest.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
#include <util/string.h>

static __attribute__((unused)) void say(const char *s) {
    write(1, s, strlen(s));
}

static int greet_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    say("hello from greet\n");
    return 0;
}

PROGRAM(greet, greet_main);

void selftest(void) {
}
