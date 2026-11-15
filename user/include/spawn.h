/*
 * Starting programs and scheduling. Since HW2. Nonstandard: these differ
 * from POSIX posix_spawn/sched_yield, so they have their own names.
 */
#ifndef SPAWN_H
#define SPAWN_H

#include <stddef.h>

#include <uapi/limits.h>
#include <uapi/types.h>

/*
 * Return convention for every call here: like raw Linux system calls, a
 * failure returns a negative errno value (e.g. -EBADF); there is no global
 * errno variable.
 */

/*
 * Starts program `name` as a child of the caller, with a copy of argv (a
 * NULL-terminated vector, conventionally starting with the name; NULL means
 * no arguments). The child becomes ready to run, but the caller keeps running
 * until it yields or waits. Returns the child's pid, -ENOENT if there is no
 * such program, -EAGAIN if the process table is full, or -E2BIG if argv
 * exceeds ARGV_MAX entries or ARG_BYTES_MAX bytes.
 */
pid_t spawn(const char *name, char *const argv[]);

/* Lets every other ready process run once, in first-in, first-out order. */
void yield(void);

#endif
