/* Scheduling. Since HW2 (cooperative). All [student]. HW3 adds preemption. */
#ifndef KERNEL_SCHED_H
#define KERNEL_SCHED_H

/*
 * HW2: moves the current process to the tail of the ready queue and runs the
 * process at its head (first-in, first-out). Returns immediately if no other
 * process is ready.
 */
void sched_yield(void);

#endif
