/* Faulting user module: reads kernel memory (user protection fault). */
#include <kernel/program.h>
#include <stdint.h>

static int fault_kern_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    volatile uint32_t *kern = (volatile uint32_t *)(uintptr_t)0xc0007000u;
    return (int)*kern;
}

PROGRAM(fault_kern, fault_kern_main);
