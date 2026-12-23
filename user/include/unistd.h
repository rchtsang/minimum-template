/* Core process and I/O calls. POSIX names and signatures. */
#ifndef UNISTD_H
#define UNISTD_H

#include <stddef.h>
#include <stdint.h>

#include <uapi/errno.h>
#include <uapi/limits.h>
#include <uapi/types.h>

/*
 * Return convention for every call here: like raw Linux system calls, a
 * failure returns a negative errno value (e.g. -EBADF); there is no global
 * errno variable.
 */

/* HW2: console I/O, processes, and test trace. */

/* Reads 1 to len bytes; waits until at least one is available. fd 0 is the console. */
ssize_t read(int fd, void *buf, size_t len);
/* Writes len bytes; fds 1 and 2 are the console. Returns len. */
ssize_t write(int fd, const void *buf, size_t len);
/* Process 1 is the initial kernel init task; children get increasing pids. */
pid_t getpid(void);
/* Ends the calling process with `status`. Returning from main does the same. */
void exit(int status) __attribute__((noreturn));
void _exit(int status) __attribute__((noreturn));
/* Emits a host-visible TRACE event (used by program tests). */
void trace(uint32_t value);

#endif
