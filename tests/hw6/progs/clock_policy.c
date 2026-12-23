/*
 * User module: hot/cold access pattern under a 5-frame cap.
 * Keeps pages 0 and 1 hot while streaming across cold pages 2..7 over 3 rounds.
 * Under Clock (second-chance), hot pages keep PTE_ACCESSED set and stay resident
 * while cold pages rotate out, producing far fewer evictions than naive FIFO.
 */
#include <kernel/program.h>
#include <stdint.h>
#include <unistd.h>

#define TOTAL_PAGES 8
#define COLD_START  2
#define ROUNDS      3

static int clock_policy_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    char *base = sbrk(TOTAL_PAGES * 4096);
    if (base == (void *)-1) {
        return 1;
    }

    volatile uint32_t *hot0 = (volatile uint32_t *)(base + 0 * 4096);
    volatile uint32_t *hot1 = (volatile uint32_t *)(base + 1 * 4096);
    *hot0 = 0x11110000u;
    *hot1 = 0x22220000u;

    for (int r = 0; r < ROUNDS; ++r) {
        for (int c = COLD_START; c < TOTAL_PAGES; ++c) {
            /* Touch both hot pages before each cold access. */
            *hot0 += 1u;
            *hot1 += 2u;

            volatile uint32_t *cold = (volatile uint32_t *)(base + c * 4096);
            if (r == 0) {
                *cold = 0xc01d0000u + (uint32_t)c;
            } else if (*cold != 0xc01d0000u + (uint32_t)c + (uint32_t)(r - 1)) {
                return 10 + c;
            }
            *cold = 0xc01d0000u + (uint32_t)c + (uint32_t)r;
        }
    }

    uint32_t steps = (uint32_t)(ROUNDS * (TOTAL_PAGES - COLD_START));
    if (*hot0 != 0x11110000u + steps || *hot1 != 0x22220000u + 2u * steps) {
        return 2;
    }
    return 0;
}

PROGRAM(clock_policy, clock_policy_main);
