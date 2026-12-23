/*
 * Waiting for child processes (POSIX <sys/wait.h> subset). Since HW2.
 *
 * Decode the status written by waitpid() with WIFEXITED(s) / WEXITSTATUS(s)
 * and WIFSIGNALED(s) / WTERMSIG(s) (defined in <uapi/wait.h>):
 *
 * ```c compile
 * #include <spawn.h>
 * static int run_and_decode(const char *prog) {
 *     pid_t pid = spawn(prog, NULL);
 *     if (pid < 0) {
 *         return -1;
 *     }
 *     int status = 0;
 *     if (waitpid(pid, &status, 0) != pid) {
 *         return -1;
 *     }
 *     if (WIFEXITED(status)) {
 *         return WEXITSTATUS(status);
 *     }
 *     return 128 + WTERMSIG(status);
 * }
 * ```
 */
#ifndef SYS_WAIT_H
#define SYS_WAIT_H

#include <stddef.h>

#include <uapi/types.h>
#include <uapi/wait.h>

/*
 * Return convention for every call here: like raw Linux system calls, a
 * failure returns a negative errno value (e.g. -EBADF); there is no global
 * errno variable.
 */

/*
 * Waits until a child exits and reaps it. pid -1 waits for any child;
 * options must be 0. Stores the child's POSIX wait status (W_EXITCODE(code)
 * for normal exit, or W_TERMSIGCODE(sig) when killed by a fault in HW5+) in
 * *status when status is non-NULL. Returns the child's pid, or -ECHILD if
 * there is no matching child.
 */
pid_t waitpid(pid_t pid, int *status, int options);

#endif
