/*
 * Scheduling and wait queues. Since HW2 (cooperative); preemptive round-robin
 * and blocking wait queues from HW3. All [student] unless noted.
 *
 * WAIT-QUEUE USAGE PATTERN (HW3+)
 * -------------------------------
 * To wait until a condition becomes true without losing wakeups to an IRQ or
 * another task, always check the condition in a loop with IRQs masked:
 *
 * ```c
 * #include <kernel/irq.h>
 *
 * static struct waitq ready_wq;
 * static volatile int item_ready = 0;
 *
 * static void wait_for_item(void) {
 *     uint32_t state = irq_save();
 *     while (!item_ready) {
 *         sched_block(&ready_wq);   // switches away; returns with IRQs masked
 *     }
 *     item_ready = 0;
 *     irq_restore(state);
 * }
 *
 * static void produce_item(void) {
 *     uint32_t state = irq_save();
 *     item_ready = 1;
 *     sched_wake_one(&ready_wq);    // or sched_wake_all(&ready_wq)
 *     irq_restore(state);
 * }
 * ```
 */
#ifndef KERNEL_SCHED_H
#define KERNEL_SCHED_H

#include <stdint.h>

#include <util/list.h>

/* [supplied] A FIFO queue of tasks blocked on some condition. */
struct waitq {
    struct list waiters;
};

/* [supplied] Initializes an empty wait queue before first use. */
void waitq_init(struct waitq *waitq);

/* Round-robin time slice in scheduler ticks (HW3). */
#define SCHED_QUANTUM_TICKS 4u

/* HW2 (preemption-safe in HW3): voluntarily yields CPU to the next ready task. */
void sched_yield(void);

/*
 * HW3: called by irq_handler() on IRQ_SYSTICK (right after timer_ack()).
 * Wakes any sleepers whose wake tick has arrived and decrements the running
 * task's remaining quantum, marking preemption pending if it hits zero.
 */
void sched_tick(void);

/*
 * HW3: called by platform/vectors.S right after irq_handler() returns (weak
 * no-op in lib/stubs.c until you define it). If preemption is pending, switches
 * to the next ready task before returning to the interrupted context.
 */
void sched_preempt_pending(void);

/* HW3: blocks the calling task for at least `ticks` scheduler ticks (0 = no-op). */
void sched_sleep(uint32_t ticks);

/*
 * HW3: appends the calling task to `waitq->waiters`, marks it blocked, and
 * switches away. Precondition: IRQs must be masked (caller's irq_save() state).
 * Postcondition: returns with IRQs still masked after being woken and resumed.
 */
void sched_block(struct waitq *waitq);

/*
 * HW3: wakes the first / all tasks blocked on `waitq` (FIFO order), placing
 * them at the tail of the ready queue. Safe from both thread and IRQ context.
 */
void sched_wake_one(struct waitq *waitq);
void sched_wake_all(struct waitq *waitq);

#endif
