/*
 * User module: tests lazy sbrk() growth, zero-fill on first touch, shrinking,
 * bounds errors, and SIGSEGV when accessing memory beyond the break.
 */
#include <kernel/program.h>
#include <spawn.h>
#include <stdint.h>
#include <sys/wait.h>
#include <unistd.h>

static int sbrk_lazy_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    char *base = sbrk(0);
    if (base == (void *)-1) {
        return 1;
    }
    /* Cannot shrink below brk_base or exceed USER_HEAP_LIMIT. */
    if (sbrk(-4096) != (void *)-1) {
        return 2;
    }
    if (sbrk(0x70000000) != (void *)-1) {
        return 3;
    }

    /* Lazily reserve 16 pages, but touch only 3 of them (0, 7, 15). */
    char *p = sbrk(16 * 4096);
    if (p != base) {
        return 4;
    }
    if (sbrk(0) != base + 16 * 4096) {
        return 5;
    }

    int pages[3] = {0, 7, 15};
    for (int i = 0; i < 3; ++i) {
        volatile uint32_t *slot = (volatile uint32_t *)(p + pages[i] * 4096);
        if (slot[0] != 0u || slot[1023] != 0u) {
            return 10 + i; /* must be zero-filled on demand */
        }
        slot[0] = 0xdead0000u + (uint32_t)pages[i];
        slot[1023] = 0xbeef0000u + (uint32_t)pages[i];
    }

    /* Shrink by 8 pages; pages 0 and 7 must remain intact. */
    if (sbrk(-8 * 4096) != base + 16 * 4096) {
        return 20;
    }
    if (sbrk(0) != base + 8 * 4096) {
        return 21;
    }
    if (*(uint32_t *)(p + 0 * 4096) != 0xdead0000u ||
        *(uint32_t *)(p + 7 * 4096) != 0xdead0007u) {
        return 22;
    }

    /* Child touching freed sbrk page must die with SIGSEGV. */
    pid_t child = spawn("sbrk_oob", NULL);
    int st = 0;
    if (child <= 0 || waitpid(child, &st, 0) != child) {
        return 23;
    }
    if (!WIFSIGNALED(st) || WTERMSIG(st) != SIGSEGV) {
        return 24;
    }

    return 0;
}

PROGRAM(sbrk_lazy, sbrk_lazy_main);
