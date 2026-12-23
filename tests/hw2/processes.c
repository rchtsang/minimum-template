/*
 * Program-API test: process lifecycle through the program API. Runs as
 * process 1 (init) and reports via SYS_TRACE (USER_TEST_PASS/FAIL).
 */
#include <errno.h>
#include <kernel/program.h>
#include <kernel/selftest.h>
#include <kernel/task.h>
#include <spawn.h>
#include <sys/wait.h>
#include <test.h>
#include <unistd.h>
#include <util/string.h>

#define CHECK(condition, code)      \
    do {                            \
        if (!(condition)) {         \
            USER_TEST_FAIL(code);   \
            return;                 \
        }                           \
    } while (0)

/* ---- test programs ---- */

static int return_seven(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    return 7;
}
PROGRAM(seven, return_seven);

static int return_pid(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    return getpid();
}
PROGRAM(mypid, return_pid);

static void __attribute__((noinline)) exit_inner(void) {
    exit(5);
}

static void __attribute__((noinline)) exit_outer(void) {
    exit_inner();
}

static int nested_exit(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    exit_outer();
    return 1;   /* not reached */
}
PROGRAM(nested, nested_exit);

static int check_arg(int argc, char *argv[]) {
    return argc == 2 && strcmp(argv[0], "checkarg") == 0 && strcmp(argv[1], "orig") == 0 ? 0 : 1;
}
PROGRAM(checkarg, check_arg);

static int idle(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    return 0;
}
PROGRAM(idle, idle);

/* Leaves a grandchild behind: spawns `seven` and exits without waiting. */
static int abandon(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    return spawn("seven", NULL) > 0 ? 0 : 1;
}
PROGRAM(abandon, abandon);

/* ---- checks ---- */

void selftest(void) {
    int status = -1;

    CHECK(getpid() == 1, 0x01);

    /* spawn + waitpid of a specific child, then no children left. */
    pid_t child = spawn("seven", NULL);
    CHECK(child > 1, 0x02);
    CHECK(waitpid(child, &status, 0) == child, 0x03);
    CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 7, 0x04);
    CHECK(waitpid(-1, &status, 0) == -ECHILD, 0x05);
    CHECK(waitpid(999, &status, 0) == -ECHILD, 0x06);

    /* A child's pid as seen by itself matches spawn's return value. */
    child = spawn("mypid", NULL);
    CHECK(waitpid(-1, &status, 0) == child &&
          WIFEXITED(status) && WEXITSTATUS(status) == child, 0x07);

    /* exit() from a nested call ends the process with that status. */
    child = spawn("nested", NULL);
    CHECK(waitpid(child, &status, 0) == child &&
          WIFEXITED(status) && WEXITSTATUS(status) == 5, 0x08);

    /* argv is copied at spawn: later changes by the parent are not seen. */
    char arg[8] = "orig";
    char *argv[] = {"checkarg", arg, NULL};
    child = spawn("checkarg", argv);
    CHECK(child > 0, 0x09);
    arg[0] = 'X';
    CHECK(waitpid(child, &status, 0) == child &&
          WIFEXITED(status) && WEXITSTATUS(status) == 0, 0x0a);

    /* Errors. */
    CHECK(spawn("no-such-program", NULL) == -ENOENT, 0x0b);
    CHECK(waitpid(-1, NULL, 1) == -EINVAL, 0x0c);

    /* The unified task table holds TASK_MAX tasks, including task 1 (init). */
    for (int i = 0; i < TASK_MAX - 1; ++i) {
        CHECK(spawn("idle", NULL) > 0, 0x10 + i);
    }
    CHECK(spawn("idle", NULL) == -EAGAIN, 0x40);
    for (int i = 0; i < TASK_MAX - 1; ++i) {
        CHECK(waitpid(-1, NULL, 0) > 0, 0x50 + i);
    }
    CHECK(waitpid(-1, NULL, 0) == -ECHILD, 0x80);
    child = spawn("idle", NULL);   /* slots are reusable after reaping */
    CHECK(child > 0 && waitpid(child, NULL, 0) == child, 0x81);

    /* Orphans are re-parented to process 1, which can then reap them. */
    child = spawn("abandon", NULL);
    CHECK(waitpid(child, &status, 0) == child &&
          WIFEXITED(status) && WEXITSTATUS(status) == 0, 0x90);
    pid_t orphan = waitpid(-1, &status, 0);
    CHECK(orphan > child && WIFEXITED(status) && WEXITSTATUS(status) == 7, 0x91);

    USER_TEST_PASS(0x200);
}
