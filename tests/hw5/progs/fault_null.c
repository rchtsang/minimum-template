/* Faulting user module: dereferences NULL (unmapped translation fault). */
#include <kernel/program.h>
#include <stdint.h>

static int fault_null_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    volatile uint32_t *bad = (volatile uint32_t *)(uintptr_t)0x0u;
    return (int)*bad;
}

PROGRAM(fault_null, fault_null_main);
