/*
 * Processes. Since HW2. All [student].
 *
 * The process table and PCB layout are your design; the contract is these
 * functions plus the program-visible semantics below, which the tests check.
 *
 * - proc_init() turns the running boot thread (kernel_main) into process 1.
 * - Each new process gets the next unused pid (2, 3, ...); pids are never 0.
 * - A process runs on its own kernel stack from kstack_alloc() (context.h).
 * - At most PROC_MAX processes exist at once, including zombies and process 1.
 * - When a process exits, its children are re-parented to process 1.
 *
 * Later homeworks add threads (HW4) and address spaces (HW5) to a process.
 */
#ifndef KERNEL_PROC_H
#define KERNEL_PROC_H

#include <uapi/types.h>

#define PROC_MAX 16

/* Creates the process table, with the calling thread as process 1. */
void proc_init(void);

/*
 * Creates a child of the current process that will run program `name` with a
 * copy of `argv` (a NULL-terminated vector within ARGV_MAX/ARG_BYTES_MAX from
 * uapi/limits.h; argv may be NULL for no arguments, in which case the child
 * sees argv = {name, NULL}). The child is made ready at the tail of the run
 * queue; the caller keeps running. Returns the child's pid, -ENOENT if there
 * is no such program, -EAGAIN if the table is full, or -E2BIG if argv
 * exceeds the limits.
 */
pid_t proc_spawn(const char *name, char *const argv[]);

/* Ends the current process with `status`; it stays a zombie until reaped. */
void proc_exit(int status) __attribute__((noreturn));

/*
 * Waits for a child to exit and reaps it. pid -1 means any child. Returns the
 * child's pid and stores its exit status in *status (if status is non-NULL),
 * or returns -ECHILD if the caller has no matching child. While waiting, the
 * caller yields (HW2) or blocks (HW3+).
 */
pid_t proc_waitpid(pid_t pid, int *status);

pid_t proc_current_pid(void);

#endif
