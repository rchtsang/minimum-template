/*
 * User module: exercises lazy downward stack growth across multiple pages
 * (within USER_STACK_PAGES = 16 KiB) and verifies guard-page overflow -> SIGSEGV.
 */
#include <kernel/program.h>
#include <spawn.h>
#include <stdint.h>
#include <sys/wait.h>
#include <unistd.h>

static int __attribute__((noinline)) deep_stack(int depth) {
    volatile uint8_t buf[2500];
    uint8_t tag = (uint8_t)(0x30 + depth);
    buf[0] = tag;
    buf[1250] = (uint8_t)(tag ^ 0xaa);
    buf[2499] = (uint8_t)(tag ^ 0x55);

    int sub = 0;
    if (depth > 1) {
        sub = deep_stack(depth - 1);
        if (sub < 0) {
            return sub;
        }
    }

    if (buf[0] != tag || buf[1250] != (uint8_t)(tag ^ 0xaa) ||
        buf[2499] != (uint8_t)(tag ^ 0x55)) {
        return -1;
    }
    return sub + depth;
}

static int stack_grow_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    /* 4 frames * ~2.5 KiB = ~10 KiB -> faults in 2-3 lazy stack pages. */
    if (deep_stack(4) != 10) {
        return 1;
    }

    pid_t child = spawn("stack_overflow", NULL);
    int st = 0;
    if (child <= 0 || waitpid(child, &st, 0) != child) {
        return 2;
    }
    if (!WIFSIGNALED(st) || WTERMSIG(st) != SIGSEGV) {
        return 3;
    }
    return 0;
}

PROGRAM(stack_grow, stack_grow_main);
