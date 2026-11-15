/* Test program for run-args. */
#include <kernel/program.h>
#include <kernel/selftest.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
#include <util/string.h>

static __attribute__((unused)) void say(const char *s) {
    write(1, s, strlen(s));
}

static int showargs_main(int argc, char *argv[]) {
    char digit[2] = {(char)('0' + argc), 0};
    say("argc=");
    say(digit);
    say(":");
    for (int i = 0; i < argc; ++i) {
        if (i > 0) {
            say(",");
        }
        say(argv[i]);
    }
    say("\n");
    return argv[argc] == 0 ? 0 : 1;
}

PROGRAM(showargs, showargs_main);

void selftest(void) {
}
