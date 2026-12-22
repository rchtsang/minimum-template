/* TRACE device: host-visible event values for tests. [supplied] */
#ifndef PLATFORM_TRACE_H
#define PLATFORM_TRACE_H

#include <stdint.h>

#include <platform/memmap.h>

#define TRACE_BASE (MMIO_VBASE + UINT32_C(0xf000))

struct __attribute__((packed, aligned(4))) trace_regs {
    uint32_t event;
};

#define TRACE ((volatile struct trace_regs *)(uintptr_t)TRACE_BASE)

/* Events the host keeps (the newest ones). */
#define TRACE_CAPACITY UINT32_C(4096)

/* Records `value`; tests compare the recorded sequence. */
void trace_event(uint32_t value);

#endif
