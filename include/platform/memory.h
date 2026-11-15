/* Kernel direct map and fatal errors. [supplied, HW1] */
#ifndef PLATFORM_MEMORY_H
#define PLATFORM_MEMORY_H

#include <stdint.h>

/*
 * The supplied startup maps all of RAM at a fixed kernel address range and
 * never changes it. Use these for DMA addresses and physical frames.
 */
void *pa_to_kva(uint32_t pa);
uint32_t kva_to_pa(const void *kva);

/* TRACE value emitted by panic() and by unexpected exceptions. */
#define PANIC_TRACE_VALUE UINT32_C(0xdead0000)

/* Prints "panic: <message>" on UART0, traces PANIC_TRACE_VALUE, and halts. */
void panic(const char *message) __attribute__((noreturn));

#endif
