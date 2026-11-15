/* Fatal errors. Since HW1. [supplied] */
#ifndef KERNEL_PANIC_H
#define KERNEL_PANIC_H

#include <stdint.h>

/* TRACE value emitted by panic() and by unexpected exceptions. */
#define PANIC_TRACE_VALUE UINT32_C(0xdead0000)

/* Prints "panic: <message>" on UART0, traces PANIC_TRACE_VALUE, and halts. */
void panic(const char *message) __attribute__((noreturn));

#endif
