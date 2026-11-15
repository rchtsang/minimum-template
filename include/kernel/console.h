/* Console on UART0. Since HW1. All functions [student]. */
#ifndef KERNEL_CONSOLE_H
#define KERNEL_CONSOLE_H

#include <stddef.h>

/*
 * Configures UART0 receive interrupts at the device and enables the UART0
 * source at the interrupt controller. CPU interrupts stay masked until
 * kernel_main calls irq_enable_cpu().
 */
void console_init(void);
/* Transmits one byte, polling for TX ready. Safe with IRQs masked. */
void console_putc(char c);
void console_write(const char *s, size_t len);
/*
 * Returns the next received byte from the IRQ-filled ring buffer.
 * HW1-HW2: spins (HW2: yields) until data arrives.
 * HW3+: blocks the calling thread on a wait queue (strengthened guarantee).
 */
char console_getc(void);
/* Called from irq_handler for the UART0 source: drains RX into the ring. */
void console_irq(void);

#endif
