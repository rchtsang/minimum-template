/*
 * Your kernel starts here. This directory is yours: add files and
 * subdirectories freely; the build compiles every .c and .S under kernel/.
 * See docs/contract.md for what the platform and the tests expect.
 */
#include <kernel/console.h>
#include <kernel/irq.h>
#include <kernel/main.h>
#include <kernel/selftest.h>
#include <platform/memory.h>

void kernel_main(const struct minemu_boot_info *boot_info) {
    (void)boot_info;

    /* HW1: console_init(); irq_enable_cpu(); selftest(); then run the shell. */
    panic("kernel_main: not implemented");
}
