/* Helper user module: shrinks sbrk and dereferences the freed page -> SIGSEGV. */
#include <kernel/program.h>
#include <stdint.h>
#include <unistd.h>

static int sbrk_oob_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    char *p = sbrk(4096);
    if (p == (void *)-1) {
        return 1;
    }
    p[0] = 7;
    if (sbrk(-4096) == (void *)-1) {
        return 2;
    }
    /* Page is now above the break and unmapped; must fault with SIGSEGV. */
    volatile char *bad = (volatile char *)p;
    return *bad;
}

PROGRAM(sbrk_oob, sbrk_oob_main);
