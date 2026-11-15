/* CPU interrupt masking and interrupt-controller sources [supplied]. */
#include <kernel/irq.h>
#include <platform/intc.h>

#define CPSR_IRQ_MASK UINT32_C(0x80)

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

void irq_enable_all(void) {
    __asm__ volatile("cpsie i" : : : "memory");
}

void irq_enable(uint32_t source) {
    uint32_t state = irq_save();
    INTC->enable |= UINT32_C(1) << source;
    irq_restore(state);
}

void irq_disable(uint32_t source) {
    uint32_t state = irq_save();
    INTC->enable &= ~(UINT32_C(1) << source);
    irq_restore(state);
}
