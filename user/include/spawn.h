/*
 * Starting programs, scheduling, and time. Since HW2 (sleep_ticks/ticks from
 * HW3). Nonstandard: these differ from POSIX posix_spawn/sched_yield/sleep, so
 * they have their own names.
 */
#ifndef SPAWN_H
#define SPAWN_H

#include <stddef.h>
#include <stdint.h>

#include <uapi/limits.h>
#include <uapi/types.h>

/*
 * Return convention for every call here: like raw Linux system calls, a
 * failure returns a negative errno value (e.g. -EBADF); there is no global
 * errno variable.
 */

/*
 * HW2: starts program `name` as a child of the caller, with a copy of argv (a
 * NULL-terminated vector, conventionally starting with the name; NULL means
 * no arguments). The child becomes ready to run, but the caller keeps running
 * until it yields, waits, or is preempted. Returns the child's pid, -ENOENT if
 * there is no such program, -EAGAIN if the task table is full, or -E2BIG if
 * argv exceeds ARGV_MAX entries or ARG_BYTES_MAX bytes.
 */
pid_t spawn(const char *name, char *const argv[]);

/* HW2: gives up the CPU to the next ready task, in FIFO order. */
void yield(void);

/* HW3: blocks for at least `ticks` scheduler ticks (0 returns 0 immediately). */
int sleep_ticks(uint32_t ticks);

/* HW3: returns the number of scheduler ticks elapsed since timer_init(). */
uint32_t ticks(void);

#endif
