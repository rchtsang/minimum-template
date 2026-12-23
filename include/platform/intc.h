/*
 * Interrupt controller MMIO registers. [supplied]
 *
 * Usage inside irq_handler():
 *   Read INTC->claim to get the highest-priority pending enabled IRQ_* source
 *   (or IRQ_NONE when none remain), service/acknowledge the peripheral so its
 *   level-triggered line deasserts, then write the same source ID to INTC->eoi.
 *   Use irq_enable(source) / irq_disable(source) from <kernel/irq.h> to toggle
 *   sources safely.
 */
#ifndef PLATFORM_INTC_H
#define PLATFORM_INTC_H

#include <stddef.h>
#include <stdint.h>

#include <platform/memmap.h>

#define INTC_BASE (MMIO_VBASE + UINT32_C(0x0000))

struct __attribute__((packed, aligned(4))) intc_regs {
    uint32_t pending;   /* bitmask of currently asserted IRQ sources */
    uint32_t enable;    /* bitmask of enabled IRQ sources */
    uint32_t claim;     /* read: highest-priority pending enabled source, or IRQ_NONE */
    uint32_t eoi;       /* write: the source ID being completed */
    uint32_t priority_systick;
    uint32_t priority_uart0;
    uint32_t priority_uart1;
    uint32_t priority_block;
};

_Static_assert(sizeof(struct intc_regs) == 32, "interrupt register size");
_Static_assert(offsetof(struct intc_regs, claim) == 8, "interrupt CLAIM offset");
_Static_assert(offsetof(struct intc_regs, eoi) == 12, "interrupt EOI offset");

#define INTC ((volatile struct intc_regs *)(uintptr_t)INTC_BASE)

/* Interrupt sources. */
#define IRQ_SYSTICK UINT32_C(0)
#define IRQ_UART0 UINT32_C(1)
#define IRQ_UART1 UINT32_C(2)
#define IRQ_BLOCK UINT32_C(3)
#define IRQ_NONE UINT32_C(0xffffffff)
#define IRQ_ENABLE_MASK UINT32_C(0x0f)

#define IRQ_PRIORITY_MASK UINT32_C(0xff)
#define IRQ_PRIORITY_SYSTICK_DEFAULT UINT32_C(0)
#define IRQ_PRIORITY_UART0_DEFAULT UINT32_C(64)
#define IRQ_PRIORITY_UART1_DEFAULT UINT32_C(64)
#define IRQ_PRIORITY_BLOCK_DEFAULT UINT32_C(128)

#endif
