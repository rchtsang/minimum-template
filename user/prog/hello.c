/*
 * A sample program: `run hello` in the shell. This directory is yours; add
 * programs with PROGRAM(name, main). Programs may use only <unistd.h>,
 * <spawn.h>, <sys/wait.h>, <errno.h> and <util/string.h>.
 */
#include <kernel/program.h>
#include <unistd.h>
#include <util/string.h>

static int hello_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    const char *message = "hello, world\n";
    write(1, message, strlen(message));
    return 0;
}

PROGRAM(hello, hello_main);
