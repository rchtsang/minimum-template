/* Periodic SysTick timer. Since HW3. All [supplied]. */
#ifndef KERNEL_TIMER_H
#define KERNEL_TIMER_H

#include <stdint.h>

/* Virtual ticks between scheduler ticks. */
#define TIMER_PERIOD_TICKS 1000u

/* [supplied] Starts periodic SysTick interrupts and enables IRQ_SYSTICK. */
void timer_init(void);
/* [supplied] Acknowledges SysTick and advances tick count; call from irq_handler. */
void timer_ack(void);
/* [supplied] Scheduler ticks elapsed since timer_init(). */
uint32_t timer_now(void);

#endif
