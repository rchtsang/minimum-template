/*
 * Console driver on UART0. Since HW1. All functions [student].
 *
 * The console is a character device backed by UART0 (<platform/uart.h>):
 *   - Output (console_putc, console_write) polls UART0->status until TX is
 *     ready, so it works even with IRQs masked (and in panic()).
 *   - Input (console_irq, console_getc, console_read) is interrupt-driven:
 *     console_irq() drains incoming bytes from UART0->rx_data into a software
 *     ring buffer (at least 64 bytes), and console_getc()/console_read() take
 *     bytes out in FIFO order.
 *
 * Critical-section rule: because console_irq() runs in interrupt context and
 * console_getc()/console_read() run in thread context, protect shared ring
 * buffer indices with irq_save()/irq_restore() (<kernel/irq.h>).
 */
#ifndef KERNEL_CONSOLE_H
#define KERNEL_CONSOLE_H

#include <stddef.h>

/*
 * Configures UART0 receive interrupts at the device (UART_CONTROL_RX_IRQ_ENABLE)
 * and enables IRQ_UART0 at the interrupt controller. CPU IRQs remain masked
 * until kernel_main() calls irq_enable_all().
 */
void console_init(void);

/* Transmits one byte, polling for UART_STATUS_TX_READY. Safe with IRQs masked. */
void console_putc(char c);

/* Transmits `len` bytes in order via console_putc(). */
void console_write(const char *s, size_t len);

/*
 * Returns the next received byte from the IRQ-filled ring buffer.
 *   HW1: waits (e.g., wfi with IRQs masked before check) until a byte arrives.
 *   HW2: yields to other ready tasks while waiting.
 *   HW3+: blocks on a wait queue until console_irq() wakes a waiter.
 */
char console_getc(void);

/*
 * Reads up to `len` bytes into `buf` and returns the number of bytes read.
 * If `len == 0`, returns 0 immediately. Otherwise waits until at least one
 * byte is available (using the same waiting rule as console_getc()), then
 * drains up to `len` currently buffered bytes without blocking further.
 */
size_t console_read(char *buf, size_t len);

/*
 * Called by irq_handler() when INTC->claim reports IRQ_UART0. Must drain all
 * available bytes while UART_STATUS_RX_READY is set so the level-triggered
 * UART0 interrupt deasserts before writing EOI.
 */
void console_irq(void);

#endif
