/* Kernel entry point. Since HW1. */
#ifndef KERNEL_MAIN_H
#define KERNEL_MAIN_H

#include <platform/boot.h>

/*
 * [student, HW1] Called once by platform/boot.S after the MMU is enabled and
 * the high-half mappings (RAM at 0xc0000000, System ROM at 0xc8000000, MMIO at
 * 0xf0000000) are active. Runs in SVC mode with IRQs masked; must not return.
 *
 * Required initialization order:
 *   1. console_init()     (HW1)
 *   2. irq_enable_all()   (HW1)
 *   3. task_init()        (HW2+)
 *   4. timer_init()       (HW3+)
 *   5. selftest()         (all HWs; supplied no-op outside test builds)
 *   6. Run the shell (directly in HW1; spawn "msh" + reap orphans in HW2+).
 */
void kernel_main(const struct boot_info *boot_info) __attribute__((noreturn));

#endif
