/* Helper user module for fork-exec: verifies argc/argv and exits with 7. */
#include <kernel/program.h>
#include <unistd.h>
#include <util/string.h>

static int echo_args_main(int argc, char *argv[]) {
    if (argc != 3) {
        return 1;
    }
    if (strcmp(argv[0], "echo_args") != 0 ||
        strcmp(argv[1], "alpha") != 0 ||
        strcmp(argv[2], "beta") != 0 ||
        argv[3] != NULL) {
        return 2;
    }
    write(1, "ARGS_OK\n", 8);
    return 7;
}

PROGRAM(echo_args, echo_args_main);
