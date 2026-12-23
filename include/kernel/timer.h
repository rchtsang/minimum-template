/*
 * Periodic SysTick timer. Since HW3. All [supplied] in platform/timer.c.
 *
 * Usage:
 *   1. Call timer_init() once in kernel_main() (after task_init(), before
 *      selftest()). This programs SysTick to fire every TIMER_PERIOD_TICKS
 *      virtual instructions and enables IRQ_SYSTICK at the controller.
 *   2. In irq_handler(), when INTC->claim returns IRQ_SYSTICK:
 *          timer_ack();
 *          sched_tick();
 *      before writing INTC->eoi = IRQ_SYSTICK.
 *   3. Use timer_now() to read the monotonic scheduler-tick counter.
 */
#ifndef KERNEL_TIMER_H
#define KERNEL_TIMER_H

#include <stdint.h>

/* Virtual instructions between periodic SysTick interrupts. */
#define TIMER_PERIOD_TICKS 1000u

/* [supplied] Starts periodic SysTick interrupts and enables IRQ_SYSTICK. */
void timer_init(void);

/* [supplied] Clears SysTick pending status and increments timer_now(). */
void timer_ack(void);

/* [supplied] Returns scheduler ticks elapsed since timer_init(). */
uint32_t timer_now(void);

#endif
