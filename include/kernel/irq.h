/*
 * Interrupt handling and critical sections. Since HW1.
 *
 * Typical critical section protecting data shared with an IRQ handler (or,
 * from HW3, with preemptive context switches):
 *
 *     uint32_t state = irq_save();
 *     // ... inspect/update shared state with IRQs masked ...
 *     irq_restore(state);   // restores prior mask state; safe to nest
 */
#ifndef KERNEL_IRQ_H
#define KERNEL_IRQ_H

#include <stdint.h>

/*
 * [student, HW1] Called by platform/vectors.S on every hardware interrupt.
 *
 * The vector stub has already saved the interrupted context on the current
 * SVC kernel stack and runs this function in SVC mode with IRQs masked.
 *
 * Loop until INTC->claim returns IRQ_NONE:
 *   1. uint32_t src = INTC->claim; if (src == IRQ_NONE) return;
 *   2. Dispatch to the driver for `src` (e.g. console_irq() for IRQ_UART0;
 *      timer_ack() + sched_tick() for IRQ_SYSTICK from HW3) so the peripheral
 *      clears its level-triggered interrupt line.
 *   3. Write `INTC->eoi = src;` to acknowledge the controller.
 */
void irq_handler(void);

/*
 * [supplied] Masks CPU IRQs and returns the previous CPSR I-bit state.
 * Pass the returned value to irq_restore() to leave IRQs masked if they were
 * already masked on entry (allowing critical sections to nest safely).
 */
uint32_t irq_save(void);
void irq_restore(uint32_t state);

/* [supplied] Unmasks CPU IRQs unconditionally (called once in kernel_main). */
void irq_enable_all(void);

/* [supplied] Enables or disables one interrupt-controller source (IRQ_*). */
void irq_enable(uint32_t source);
void irq_disable(uint32_t source);

#endif
