/* Periodic SysTick timer [supplied]. See <kernel/timer.h>. */
#include <kernel/irq.h>
#include <kernel/timer.h>
#include <platform/intc.h>
#include <platform/systick.h>

static volatile uint32_t tick_count;

void timer_init(void) {
    tick_count = 0;
    SYSTICK->period = TIMER_PERIOD_TICKS;
    SYSTICK->control =
        SYSTICK_CONTROL_ENABLE | SYSTICK_CONTROL_PERIODIC | SYSTICK_CONTROL_IRQ_ENABLE;
    irq_enable(IRQ_SYSTICK);
}

void timer_ack(void) {
    SYSTICK->ack = SYSTICK_ACK;
    tick_count = tick_count + 1;
}

uint32_t timer_now(void) {
    return tick_count;
}
