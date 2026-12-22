/* Deterministic random-number generator. [supplied] */
#ifndef PLATFORM_RNG_H
#define PLATFORM_RNG_H

#include <stdint.h>

#include <platform/memmap.h>

#define RNG_BASE (MMIO_VBASE + UINT32_C(0x3000))

struct __attribute__((packed, aligned(4))) rng_regs {
    uint32_t seed;
    uint32_t data;
    uint32_t state;
};

_Static_assert(sizeof(struct rng_regs) == 12, "rng register size");

#define RNG ((volatile struct rng_regs *)(uintptr_t)RNG_BASE)
#define RNG_DEFAULT_SEED UINT32_C(0x4d454d55)

#endif
