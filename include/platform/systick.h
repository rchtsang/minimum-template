/* SysTick timer. [supplied] */
#ifndef PLATFORM_SYSTICK_H
#define PLATFORM_SYSTICK_H

#include <stddef.h>
#include <stdint.h>

#include <platform/memmap.h>

#define SYSTICK_BASE (MMIO_VBASE + UINT32_C(0x1000))

struct __attribute__((packed, aligned(4))) systick_regs {
    uint32_t period;
    uint32_t control;
    uint32_t status;
    uint32_t ack;
};

_Static_assert(sizeof(struct systick_regs) == 16, "systick register size");
_Static_assert(offsetof(struct systick_regs, ack) == 12, "systick ACK offset");

#define SYSTICK ((volatile struct systick_regs *)(uintptr_t)SYSTICK_BASE)

#define SYSTICK_CONTROL_ENABLE UINT32_C(1)
#define SYSTICK_CONTROL_PERIODIC UINT32_C(2)
#define SYSTICK_CONTROL_IRQ_ENABLE UINT32_C(4)
#define SYSTICK_STATUS_PENDING UINT32_C(1)
#define SYSTICK_ACK UINT32_C(1)

#endif
