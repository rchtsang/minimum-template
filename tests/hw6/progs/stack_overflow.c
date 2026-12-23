/* Helper user module: overflows stack past USER_STACK_PAGES into guard page -> SIGSEGV. */
#include <kernel/program.h>
#include <stdint.h>

static int __attribute__((noinline)) recurse_past_guard(int depth) {
    volatile uint8_t chunk[2048];
    chunk[0] = (uint8_t)depth;
    chunk[2047] = (uint8_t)(depth ^ 0x55);
    if (depth >= 32) {
        return chunk[0];
    }
    return chunk[0] + recurse_past_guard(depth + 1);
}

static int stack_overflow_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    return recurse_past_guard(1);
}

PROGRAM(stack_overflow, stack_overflow_main);
