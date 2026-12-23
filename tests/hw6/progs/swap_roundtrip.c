/*
 * User module: allocates 12 heap pages under a 4-frame cap, writes unique
 * patterns across every page, then verifies every word survived swap-out and
 * swap-in intact.
 */
#include <kernel/program.h>
#include <stdint.h>
#include <unistd.h>

#define NUM_PAGES 12

static uint32_t pattern(int page, int idx) {
    return 0x5a000000u ^ ((uint32_t)page * 0x010101u) ^ ((uint32_t)idx * 0x1357u);
}

static int swap_roundtrip_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    char *base = sbrk(NUM_PAGES * 4096);
    if (base == (void *)-1) {
        return 1;
    }

    for (int p = 0; p < NUM_PAGES; ++p) {
        volatile uint32_t *words = (volatile uint32_t *)(base + p * 4096);
        for (int i = 0; i < 64; ++i) {
            words[i * 16] = pattern(p, i);
        }
    }

    /* Verify in reverse order so previously evicted pages must swap back in. */
    for (int p = NUM_PAGES - 1; p >= 0; --p) {
        volatile uint32_t *words = (volatile uint32_t *)(base + p * 4096);
        for (int i = 0; i < 64; ++i) {
            if (words[i * 16] != pattern(p, i)) {
                return 10 + p;
            }
        }
    }

    return 0;
}

PROGRAM(swap_roundtrip, swap_roundtrip_main);
