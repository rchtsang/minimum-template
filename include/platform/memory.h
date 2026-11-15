/* The kernel's direct map of RAM. [supplied, HW1] */
#ifndef PLATFORM_MEMORY_H
#define PLATFORM_MEMORY_H

#include <stdint.h>

/*
 * The supplied startup maps all of RAM at a fixed kernel address range and
 * never changes it. Use these for DMA addresses and physical frames.
 */
void *pa_to_kva(uint32_t pa);
uint32_t kva_to_pa(const void *kva);

#endif
