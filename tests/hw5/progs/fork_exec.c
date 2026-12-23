/*
 * User module: exercises fork() address-space isolation and execv() argument
 * passing and error handling.
 */
#include <errno.h>
#include <kernel/program.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
#include <util/string.h>

static int global_var = 20;

static int fork_exec_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    int local_var = 10;
    pid_t parent_pid = getpid();

    /* 1. fork() isolates both stack and data pages between parent and child. */
    pid_t child = fork();
    if (child < 0) {
        return 1;
    }
    if (child == 0) {
        if (getpid() == parent_pid) {
            return 2;
        }
        local_var = 99;
        global_var = 88;
        yield();
        if (local_var != 99 || global_var != 88) {
            return 3;
        }
        return 42;
    }

    int status = -1;
    if (waitpid(child, &status, 0) != child) {
        return 4;
    }
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 42) {
        return 5;
    }
    if (local_var != 10 || global_var != 20) {
        return 6;
    }

    /* 2. Failed execv() returns -ENOENT and leaves the caller intact. */
    if (execv("no-such-module", NULL) != -ENOENT) {
        return 7;
    }
    if (local_var != 10 || global_var != 20) {
        return 8;
    }

    /* 3. fork() + execv() replaces image and passes argv cleanly. */
    pid_t c2 = fork();
    if (c2 < 0) {
        return 9;
    }
    if (c2 == 0) {
        char *args[] = {"echo_args", "alpha", "beta", NULL};
        execv("echo_args", args);
        return 99;
    }

    status = -1;
    if (waitpid(c2, &status, 0) != c2) {
        return 10;
    }
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 7) {
        return 11;
    }

    return 0;
}

PROGRAM(fork_exec, fork_exec_main);
