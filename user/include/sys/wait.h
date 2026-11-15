/* Waiting for children. Since HW2. */
#ifndef SYS_WAIT_H
#define SYS_WAIT_H

#include <stddef.h>

#include <uapi/types.h>

/*
 * Return convention for every call here: like raw Linux system calls, a
 * failure returns a negative errno value (e.g. -EBADF); there is no global
 * errno variable.
 */

/*
 * Waits until a child exits and reaps it. pid -1 waits for any child;
 * options must be 0. Stores the child's exit status (the value passed to
 * exit() or returned from main) in *status when status is non-NULL. Returns
 * the child's pid, or -ECHILD if there is no matching child.
 */
pid_t waitpid(pid_t pid, int *status, int options);

#endif
