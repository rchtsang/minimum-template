/* Interrupt handling. Since HW1. */
#ifndef KERNEL_IRQ_H
#define KERNEL_IRQ_H

#include <stdint.h>

/*
 * [student, HW1] Called by the platform's IRQ entry for every interrupt.
 *
 * The entry has already saved the interrupted context on the current
 * supervisor-mode stack and runs this function in SVC mode with IRQs masked.
 * Claim each pending source from the interrupt controller, dispatch it (e.g.
 * console_irq() for UART0), and write EOI for it, until CLAIM reports no
 * source. The interrupted code resumes when this returns.
 */
void irq_handler(void);

/* [supplied] Mask IRQs and return the previous mask state; restore it. Nest freely. */
uint32_t irq_save(void);
void irq_restore(uint32_t state);

/* [supplied] Unmask IRQs on the CPU (used once, after initialization). */
void irq_enable_cpu(void);

/* [supplied] Enable or disable one interrupt-controller source (MINEMU_IRQ_*). */
void irq_enable_source(uint32_t source);
void irq_disable_source(uint32_t source);

#endif
