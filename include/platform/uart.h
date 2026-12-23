/*
 * UART0 and UART1 MMIO registers. [supplied]
 *
 * Polled transmit and IRQ-driven receive pattern:
 *
 * ```c
 * static void uart0_putc(char c) {
 *     while ((UART0->status & UART_STATUS_TX_READY) == 0U) {
 *     }
 *     UART0->tx_data = (uint8_t)c;
 * }
 *
 * static void uart0_drain_rx(void) {
 *     while ((UART0->status & UART_STATUS_RX_READY) != 0U) {
 *         char c = (char)UART0->rx_data;
 *         (void)c;
 *     }
 * }
 * ```
 */
#ifndef PLATFORM_UART_H
#define PLATFORM_UART_H

#include <stddef.h>
#include <stdint.h>

#include <platform/memmap.h>

#define UART0_BASE (MMIO_VBASE + UINT32_C(0x4000))
#define UART1_BASE (MMIO_VBASE + UINT32_C(0x5000))

struct __attribute__((packed, aligned(4))) uart_regs {
    uint32_t rx_data;   /* read: dequeue one received byte (low 8 bits) */
    uint32_t tx_data;   /* write: enqueue one byte to transmit (low 8 bits) */
    uint32_t status;    /* bit 0: RX_READY, bit 1: TX_READY */
    uint32_t control;   /* bit 0: RX_IRQ_ENABLE */
};

_Static_assert(sizeof(struct uart_regs) == 16, "uart register size");
_Static_assert(offsetof(struct uart_regs, control) == 12, "uart CONTROL offset");

#define UART0 ((volatile struct uart_regs *)(uintptr_t)UART0_BASE)
#define UART1 ((volatile struct uart_regs *)(uintptr_t)UART1_BASE)

#define UART_STATUS_RX_READY UINT32_C(1)
#define UART_STATUS_TX_READY UINT32_C(2)
#define UART_CONTROL_RX_IRQ_ENABLE UINT32_C(1)

/* Bytes the hardware device buffers in each direction. */
#define UART_RX_FIFO_SIZE UINT32_C(4096)
#define UART_TX_FIFO_SIZE UINT32_C(8192)

#endif
