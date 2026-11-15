/* Kernel entry. Since HW1. */
#ifndef KERNEL_MAIN_H
#define KERNEL_MAIN_H

#include <platform/boot.h>

/*
 * [student, HW1] Called once by the platform startup in SVC mode, with the MMU
 * on, IRQs masked, and the boot-info record at `boot_info`. Must not return;
 * if it does, the platform panics.
 *
 * Required order: console_init(), irq_enable_cpu(), selftest(), then the shell.
 */
void kernel_main(const struct minemu_boot_info *boot_info) __attribute__((noreturn));

#endif
