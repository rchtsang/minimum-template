#ifndef PLATFORM_MMIO_H
#define PLATFORM_MMIO_H

#include <stddef.h>
#include <stdint.h>

#define MEMU_BOOT_ROM_BASE UINT32_C(0x00000000)
#define MEMU_BOOT_ROM_SIZE UINT32_C(0x00010000)
#define MEMU_SYSTEM_ROM_BASE UINT32_C(0x08000000)
#define MEMU_SYSTEM_ROM_SIZE UINT32_C(0x01000000)
#define MEMU_MMIO_PAGE_SIZE UINT32_C(0x00001000)
#define MEMU_INTERRUPT_BASE UINT32_C(0x10000000)
#define MEMU_SYSTICK_BASE UINT32_C(0x10001000)
#define MEMU_BLOCK_BASE UINT32_C(0x10002000)
#define MEMU_RNG_BASE UINT32_C(0x10003000)
#define MEMU_UART0_BASE UINT32_C(0x10004000)
#define MEMU_UART1_BASE UINT32_C(0x10005000)
#define MEMU_TRACE_BASE UINT32_C(0x1000f000)
#define MEMU_RAM_BASE UINT32_C(0x40000000)
#define MEMU_RAM_SIZE UINT32_C(0x04000000)
#define MEMU_KERNEL_DIRECT_BASE UINT32_C(0xc0000000)
#define MEMU_KERNEL_DIRECT_SIZE MEMU_RAM_SIZE

#define MEMU_MMIO_READ32(address) (*(volatile const uint32_t *)(uintptr_t)(address))
#define MEMU_MMIO_WRITE32(address, value) \
    (*(volatile uint32_t *)(uintptr_t)(address) = (uint32_t)(value))

#define MEMU_UART_STATUS_RX_READY UINT32_C(1)
#define MEMU_UART_STATUS_TX_READY UINT32_C(2)
#define MEMU_UART_CONTROL_RX_IRQ_ENABLE UINT32_C(1)

#define MEMU_SYSTICK_CONTROL_ENABLE UINT32_C(1)
#define MEMU_SYSTICK_CONTROL_PERIODIC UINT32_C(2)
#define MEMU_SYSTICK_CONTROL_IRQ_ENABLE UINT32_C(4)
#define MEMU_SYSTICK_STATUS_PENDING UINT32_C(1)
#define MEMU_SYSTICK_ACK UINT32_C(1)

#define MEMU_BLOCK_COMMAND_READ UINT32_C(1)
#define MEMU_BLOCK_COMMAND_WRITE UINT32_C(2)
#define MEMU_BLOCK_STATUS_BUSY UINT32_C(1)
#define MEMU_BLOCK_STATUS_COMPLETE UINT32_C(2)
#define MEMU_BLOCK_STATUS_ERROR UINT32_C(4)
#define MEMU_BLOCK_CONTROL_IRQ_ENABLE UINT32_C(1)
#define MEMU_BLOCK_ACK UINT32_C(1)
#define MEMU_BLOCK_SECTOR_SIZE UINT32_C(512)
#define MEMU_BLOCK_COMPLETION_TICKS UINT32_C(32)
#define MEMU_BLOCK_ERROR_NONE UINT32_C(0)
#define MEMU_BLOCK_ERROR_NO_MEDIA UINT32_C(1)
#define MEMU_BLOCK_ERROR_BUSY UINT32_C(2)
#define MEMU_BLOCK_ERROR_INVALID_COMMAND UINT32_C(3)
#define MEMU_BLOCK_ERROR_INVALID_DMA UINT32_C(4)
#define MEMU_BLOCK_ERROR_INVALID_LBA UINT32_C(5)
#define MEMU_BLOCK_ERROR_DEFERRED_PERSISTENCE UINT32_C(6)
#define MEMU_BLOCK_ERROR_INVALID_UNIT UINT32_C(7)
#define MEMU_BLOCK_UNIT_FILESYSTEM UINT32_C(0)
#define MEMU_BLOCK_UNIT_SWAP UINT32_C(1)

#define MEMU_IRQ_SYSTICK UINT32_C(0)
#define MEMU_IRQ_UART0 UINT32_C(1)
#define MEMU_IRQ_UART1 UINT32_C(2)
#define MEMU_IRQ_BLOCK UINT32_C(3)
#define MEMU_IRQ_NONE UINT32_C(0xffffffff)
#define MEMU_IRQ_ENABLE_MASK UINT32_C(0x0f)
#define MEMU_IRQ_PRIORITY_MASK UINT32_C(0xff)
#define MEMU_IRQ_PRIORITY_SYSTICK_RESET UINT32_C(0)
#define MEMU_IRQ_PRIORITY_UART0_RESET UINT32_C(64)
#define MEMU_IRQ_PRIORITY_UART1_RESET UINT32_C(64)
#define MEMU_IRQ_PRIORITY_BLOCK_RESET UINT32_C(128)

#define MEMU_RNG_DEFAULT_SEED UINT32_C(0x4d454d55)
#define MEMU_UART_RX_CAPACITY UINT32_C(4096)
#define MEMU_UART_TX_CAPACITY UINT32_C(8192)
#define MEMU_TRACE_CAPACITY UINT32_C(4096)

struct __attribute__((packed, aligned(4))) memu_interrupt_regs {
    uint32_t pending;
    uint32_t enable;
    uint32_t claim;
    uint32_t eoi;
    uint32_t priority_systick;
    uint32_t priority_uart0;
    uint32_t priority_uart1;
    uint32_t priority_block;
};

struct __attribute__((packed, aligned(4))) memu_systick_regs {
    uint32_t period;
    uint32_t control;
    uint32_t status;
    uint32_t ack;
};

struct __attribute__((packed, aligned(4))) memu_block_regs {
    uint32_t command;
    uint32_t lba;
    uint32_t sector_count;
    uint32_t dma_paddr;
    uint32_t status;
    uint32_t error;
    uint32_t ack;
    uint32_t control;
    uint32_t unit;
};

struct __attribute__((packed, aligned(4))) memu_rng_regs {
    uint32_t seed;
    uint32_t data;
    uint32_t state;
};

struct __attribute__((packed, aligned(4))) memu_uart_regs {
    uint32_t rx_data;
    uint32_t tx_data;
    uint32_t status;
    uint32_t control;
};

struct __attribute__((packed, aligned(4))) memu_trace_regs {
    uint32_t event;
};

_Static_assert(sizeof(struct memu_interrupt_regs) == 32, "interrupt register size");
_Static_assert(_Alignof(struct memu_interrupt_regs) == 4, "interrupt register alignment");
_Static_assert(offsetof(struct memu_interrupt_regs, claim) == 8, "interrupt CLAIM offset");
_Static_assert(offsetof(struct memu_interrupt_regs, eoi) == 12, "interrupt EOI offset");
_Static_assert(sizeof(struct memu_systick_regs) == 16, "systick register size");
_Static_assert(_Alignof(struct memu_systick_regs) == 4, "systick register alignment");
_Static_assert(offsetof(struct memu_systick_regs, ack) == 12, "systick ACK offset");
_Static_assert(sizeof(struct memu_block_regs) == 36, "block register size");
_Static_assert(_Alignof(struct memu_block_regs) == 4, "block register alignment");
_Static_assert(offsetof(struct memu_block_regs, control) == 28, "block CONTROL offset");
_Static_assert(offsetof(struct memu_block_regs, unit) == 32, "block UNIT offset");
_Static_assert(sizeof(struct memu_rng_regs) == 12, "rng register size");
_Static_assert(_Alignof(struct memu_rng_regs) == 4, "rng register alignment");
_Static_assert(sizeof(struct memu_uart_regs) == 16, "uart register size");
_Static_assert(_Alignof(struct memu_uart_regs) == 4, "uart register alignment");
_Static_assert(offsetof(struct memu_uart_regs, control) == 12, "uart CONTROL offset");
_Static_assert(sizeof(struct memu_trace_regs) == 4, "trace register size");
_Static_assert(_Alignof(struct memu_trace_regs) == 4, "trace register alignment");

#define MEMU_INTERRUPT ((volatile struct memu_interrupt_regs *)(uintptr_t)MEMU_INTERRUPT_BASE)
#define MEMU_SYSTICK ((volatile struct memu_systick_regs *)(uintptr_t)MEMU_SYSTICK_BASE)
#define MEMU_BLOCK ((volatile struct memu_block_regs *)(uintptr_t)MEMU_BLOCK_BASE)
#define MEMU_RNG ((volatile struct memu_rng_regs *)(uintptr_t)MEMU_RNG_BASE)
#define MEMU_UART0 ((volatile struct memu_uart_regs *)(uintptr_t)MEMU_UART0_BASE)
#define MEMU_UART1 ((volatile struct memu_uart_regs *)(uintptr_t)MEMU_UART1_BASE)
#define MEMU_TRACE ((volatile struct memu_trace_regs *)(uintptr_t)MEMU_TRACE_BASE)

#endif
