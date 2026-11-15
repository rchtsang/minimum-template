/*
 * Selftest: after console_init() and irq_enable_cpu(), UART0 receive
 * interrupts are enabled at the device and at the interrupt controller, and
 * the CPU accepts IRQs.
 */
#include <kernel/selftest.h>
#include <platform/mmio.h>

void selftest(void) {
    uint32_t cpsr;
    __asm__ volatile("mrs %0, cpsr" : "=r"(cpsr));
    TEST_REQUIRE((MINEMU_UART0->control & MINEMU_UART_CONTROL_RX_IRQ_ENABLE) != 0U, 0x1);
    TEST_REQUIRE((MINEMU_INTERRUPT->enable & (UINT32_C(1) << MINEMU_IRQ_UART0)) != 0U, 0x2);
    TEST_REQUIRE((cpsr & UINT32_C(0x80)) == 0U, 0x3);
    TEST_PASS(0x101);
}
