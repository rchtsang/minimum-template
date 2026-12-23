/*
 * User module: verifies that faulting children (NULL deref and kernel read)
 * are terminated with SIGSEGV while the kernel and parent remain healthy.
 */
#include <kernel/program.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

static int user_isolation_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    pid_t p1 = spawn("fault_null", NULL);
    int st = 0;
    if (p1 <= 0 || waitpid(p1, &st, 0) != p1) {
        return 1;
    }
    if (!WIFSIGNALED(st) || WTERMSIG(st) != SIGSEGV) {
        return 2;
    }

    pid_t p2 = spawn("fault_kern", NULL);
    st = 0;
    if (p2 <= 0 || waitpid(p2, &st, 0) != p2) {
        return 3;
    }
    if (!WIFSIGNALED(st) || WTERMSIG(st) != SIGSEGV) {
        return 4;
    }

    /* Confirm normal child execution still succeeds after faults. */
    pid_t p3 = spawn("hello", NULL);
    st = -1;
    if (p3 <= 0 || waitpid(p3, &st, 0) != p3) {
        return 5;
    }
    if (!WIFEXITED(st) || WEXITSTATUS(st) != 0) {
        return 6;
    }

    return 0;
}

PROGRAM(user_isolation, user_isolation_main);
