/* Interrupt dispatch. See include/kernel/irq.h. */
#include <kernel/irq.h>
#include <platform/memory.h>

void irq_handler(void) {
    /* HW1: claim each pending source, dispatch it, and write EOI. */
    panic("irq_handler: not implemented");
}
