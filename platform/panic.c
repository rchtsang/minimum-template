/*
 * panic() and reports of unexpected exceptions [supplied]. Output is polled
 * on UART0 so it works with interrupts masked and before the console exists.
 */
#include <kernel/panic.h>
#include <platform/trace.h>
#include <platform/trap.h>
#include <platform/uart.h>

/* Polled UART0 output, usable with IRQs masked and before the console exists. */
static void raw_putc(char c) {
    while ((UART0->status & UART_STATUS_TX_READY) == 0U) {
    }
    UART0->tx_data = (uint8_t)c;
}

static void raw_puts(const char *s) {
    while (*s != '\0') {
        raw_putc(*s++);
    }
}

static void raw_hex(uint32_t value) {
    raw_puts("0x");
    for (int shift = 28; shift >= 0; shift -= 4) {
        raw_putc("0123456789abcdef"[(value >> shift) & 0xfU]);
    }
}

static __attribute__((noreturn)) void halt(void) {
    __asm__ volatile("cpsid if" : : : "memory");
    trace_event(PANIC_TRACE_VALUE);
    for (;;) {
        __asm__ volatile("wfi");
    }
}

void panic(const char *message) {
    __asm__ volatile("cpsid if" : : : "memory");
    raw_puts("\npanic: ");
    raw_puts(message);
    raw_putc('\n');
    halt();
}

/* Called by the vectors for undefined instructions, SVC, and aborts. */
void __attribute__((noreturn)) platform_exception(const struct trap_frame *frame) {
    const char *name = "exception";
    switch (frame->exception_id) {
    case TRAP_UNDEFINED:
        name = "undefined instruction";
        break;
    case TRAP_SVC:
        name = "SVC";
        break;
    case TRAP_PREFETCH_ABORT:
        name = "prefetch abort";
        break;
    case TRAP_DATA_ABORT:
        name = "data abort";
        break;
    }
    __asm__ volatile("cpsid if" : : : "memory");
    raw_puts("\npanic: unexpected ");
    raw_puts(name);
    raw_puts(" at pc ");
    raw_hex(frame->fault_pc);
    if (frame->exception_id == TRAP_PREFETCH_ABORT ||
        frame->exception_id == TRAP_DATA_ABORT) {
        raw_puts(" (dfsr ");
        raw_hex(frame->dfsr);
        raw_puts(", dfar ");
        raw_hex(frame->dfar);
        raw_putc(')');
    }
    raw_putc('\n');
    halt();
}

void __attribute__((noreturn)) platform_unexpected_reset(void) {
    panic("jump to the reset vector");
}

void __attribute__((noreturn)) platform_kernel_returned(void) {
    panic("kernel_main returned");
}
