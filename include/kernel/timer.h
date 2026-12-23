/*
 * Periodic SysTick timer. Since HW3. All [supplied] in platform/timer.c.
 *
 * Usage inside irq_handler() when INTC->claim reports IRQ_SYSTICK:
 *
 * ```c body
 * #include <kernel/sched.h>
 * #include <platform/intc.h>
 * uint32_t src = INTC->claim;
 * if (src == IRQ_SYSTICK) {
 *     timer_ack();
 *     sched_tick();
 *     INTC->eoi = src;
 * }
 * ```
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
