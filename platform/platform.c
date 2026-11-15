/* Platform services [supplied]: direct map, panic, IRQ masking, TRACE. */
#include <kernel/irq.h>
#include <platform/memory.h>
#include <platform/mmio.h>
#include <platform/trace.h>
#include <platform/trap.h>

#define DIRECT_MAP_OFFSET (MINEMU_KERNEL_DIRECT_BASE - MINEMU_RAM_BASE)
#define CPSR_IRQ_MASK UINT32_C(0x80)

void *pa_to_kva(uint32_t pa) {
    if (pa < MINEMU_RAM_BASE || pa - MINEMU_RAM_BASE >= MINEMU_RAM_SIZE) {
        panic("pa_to_kva: address outside RAM");
    }
    return (void *)(uintptr_t)(pa + DIRECT_MAP_OFFSET);
}

uint32_t kva_to_pa(const void *kva) {
    uint32_t va = (uint32_t)(uintptr_t)kva;
    if (va < MINEMU_KERNEL_DIRECT_BASE || va - MINEMU_KERNEL_DIRECT_BASE >= MINEMU_RAM_SIZE) {
        panic("kva_to_pa: address outside the kernel direct map");
    }
    return va - DIRECT_MAP_OFFSET;
}

void minemu_trace_event(uint32_t value) {
    MINEMU_TRACE->event = value;
}

uint32_t irq_save(void) {
    uint32_t cpsr;
    __asm__ volatile("mrs %0, cpsr\n\tcpsid i" : "=r"(cpsr) : : "memory");
    return cpsr & CPSR_IRQ_MASK;
}

void irq_restore(uint32_t state) {
    if ((state & CPSR_IRQ_MASK) == 0U) {
        __asm__ volatile("cpsie i" : : : "memory");
    }
}

void irq_enable_cpu(void) {
    __asm__ volatile("cpsie i" : : : "memory");
}

void irq_enable_source(uint32_t source) {
    uint32_t state = irq_save();
    MINEMU_INTERRUPT->enable |= UINT32_C(1) << source;
    irq_restore(state);
}

void irq_disable_source(uint32_t source) {
    uint32_t state = irq_save();
    MINEMU_INTERRUPT->enable &= ~(UINT32_C(1) << source);
    irq_restore(state);
}

/* Polled UART0 output, usable with IRQs masked and before the console exists. */
static void raw_putc(char c) {
    while ((MINEMU_UART0->status & MINEMU_UART_STATUS_TX_READY) == 0U) {
    }
    MINEMU_UART0->tx_data = (uint8_t)c;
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
    minemu_trace_event(PANIC_TRACE_VALUE);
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
void __attribute__((noreturn)) platform_exception(const struct minemu_trap_frame *frame) {
    const char *name = "exception";
    switch (frame->exception_id) {
    case MINEMU_EXCEPTION_UNDEFINED:
        name = "undefined instruction";
        break;
    case MINEMU_EXCEPTION_SVC:
        name = "SVC";
        break;
    case MINEMU_EXCEPTION_PREFETCH_ABORT:
        name = "prefetch abort";
        break;
    case MINEMU_EXCEPTION_DATA_ABORT:
        name = "data abort";
        break;
    }
    __asm__ volatile("cpsid if" : : : "memory");
    raw_puts("\npanic: unexpected ");
    raw_puts(name);
    raw_puts(" at pc ");
    raw_hex(frame->fault_pc);
    if (frame->exception_id == MINEMU_EXCEPTION_PREFETCH_ABORT ||
        frame->exception_id == MINEMU_EXCEPTION_DATA_ABORT) {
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
