/* UART0 and UART1. [supplied] */
#ifndef PLATFORM_UART_H
#define PLATFORM_UART_H

#include <stddef.h>
#include <stdint.h>

#include <platform/memmap.h>

#define UART0_BASE (MMIO_VBASE + UINT32_C(0x4000))
#define UART1_BASE (MMIO_VBASE + UINT32_C(0x5000))

struct __attribute__((packed, aligned(4))) uart_regs {
    uint32_t rx_data;
    uint32_t tx_data;
    uint32_t status;
    uint32_t control;
};

_Static_assert(sizeof(struct uart_regs) == 16, "uart register size");
_Static_assert(offsetof(struct uart_regs, control) == 12, "uart CONTROL offset");

#define UART0 ((volatile struct uart_regs *)(uintptr_t)UART0_BASE)
#define UART1 ((volatile struct uart_regs *)(uintptr_t)UART1_BASE)

#define UART_STATUS_RX_READY UINT32_C(1)
#define UART_STATUS_TX_READY UINT32_C(2)
#define UART_CONTROL_RX_IRQ_ENABLE UINT32_C(1)

/* Bytes the device buffers in each direction. */
#define UART_RX_FIFO_SIZE UINT32_C(4096)
#define UART_TX_FIFO_SIZE UINT32_C(8192)

#endif
