/*
 * Scheduling and wait queues. Since HW2 (cooperative); preemptive round-robin
 * and blocking wait queues from HW3. All [student] unless noted.
 */
#ifndef KERNEL_SCHED_H
#define KERNEL_SCHED_H

#include <stdint.h>

#include <util/list.h>

/* [supplied] A FIFO queue of tasks blocked on some condition. */
struct waitq {
    struct list waiters;
};

/* [supplied] Initializes an empty wait queue. */
void waitq_init(struct waitq *waitq);

/* Round-robin quantum in scheduler ticks (HW3). */
#define SCHED_QUANTUM_TICKS 4u

/* HW2 (preemption-safe in HW3): give up the CPU to the next ready task. */
void sched_yield(void);

/*
 * HW3: called by irq_handler() on IRQ_SYSTICK (after timer_ack()). Wakes due
 * sleepers and charges the running task's quantum.
 */
void sched_tick(void);

/*
 * HW3: called by platform/vectors.S right after irq_handler() (weak no-op in
 * lib/stubs.c until implemented). Switches tasks if preemption is pending.
 */
void sched_preempt_pending(void);

/* HW3: blocks the calling task for at least `ticks` scheduler ticks (0 = no-op). */
void sched_sleep(uint32_t ticks);

/*
 * HW3: blocks the calling task at the tail of `waitq` and switches away.
 * Must be called with IRQs masked (the caller's irq_save() state); returns
 * with IRQs still masked after being woken and rescheduled.
 */
void sched_block(struct waitq *waitq);

/*
 * HW3: wakes the first / all tasks blocked on `waitq` (FIFO order), placing
 * them at the tail of the ready queue. Safe from both thread and IRQ context.
 */
void sched_wake_one(struct waitq *waitq);
void sched_wake_all(struct waitq *waitq);

#endif
