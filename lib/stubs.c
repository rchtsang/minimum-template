/*
 * Weak default stubs for student-implemented kernel hooks [supplied].
 *
 * Define the corresponding function anywhere under kernel/ and the linker
 * automatically selects your definition over these defaults.
 */
#include <kernel/irq.h>
#include <kernel/main.h>
#include <kernel/panic.h>
#include <platform/trap.h>

__attribute__((weak)) void kernel_main(const struct boot_info *boot_info) {
    (void)boot_info;
    panic("kernel_main: not implemented");
}

__attribute__((weak)) void irq_handler(void) {
    panic("irq_handler: not implemented");
}

/* Overridden in HW3 to trigger preemptive rescheduling on IRQ return. */
__attribute__((weak)) void sched_preempt_pending(void) {
}

/* Overridden in HW5 to handle user-mode system calls (svc #0). */
__attribute__((weak)) void svc_handler(struct trap_frame *frame) {
    platform_exception(frame);
}

/* Overridden in HW5/HW6 to handle user-mode prefetch and data aborts. */
__attribute__((weak)) void abort_handler(struct trap_frame *frame) {
    platform_exception(frame);
}
