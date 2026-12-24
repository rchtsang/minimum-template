/*
 * Unified tasks (Linux task_struct style). Since HW2. All [student].
 *
 * Every schedulable entity in minimum is a task in a single table of TASK_MAX
 * slots: processes (HW2), internal kernel threads (HW3, mm == NULL), and
 * POSIX-style user threads sharing a process's tgid/files/mm (HW4+).
 *
 * - task_init() turns the running boot thread (kernel_main) into task/process
 *   1 (init).
 * - Each new task gets the next unused id (2, 3, ...); ids are never 0.
 * - For a process (spawn/fork), tgid == tid (its process ID).
 * - Every non-boot task runs on its own kernel stack from kstack_alloc().
 * - At most TASK_MAX tasks exist at once, including zombies and task 1.
 * - When a process exits, its children are re-parented to process 1.
 */
#ifndef KERNEL_TASK_H
#define KERNEL_TASK_H

#include <uapi/types.h>
#include <uapi/wait.h>

#define TASK_MAX 32

/* Creates the task table, with the calling boot thread as process 1 (init). */
void task_init(void);

/*
 * Creates a child process of the current task that will run program `name`
 * with a copy of `argv` (a NULL-terminated vector within ARGV_MAX/ARG_BYTES_MAX
 * from uapi/limits.h; argv may be NULL for no arguments, in which case the
 * child sees argv = {name, NULL}). The child is made ready at the tail of the
 * run queue; the caller keeps running. Returns the child's pid, -ENOENT if
 * there is no such program, -EAGAIN if the task table is full, or -E2BIG if
 * argv exceeds the limits.
 */
pid_t task_spawn(const char *name, char *const argv[]);

/* Ends the current process with normal exit code `status` (encoded as
   W_EXITCODE(status) for waitpid()); stays a zombie until reaped. */
void task_exit(int status) __attribute__((noreturn));

/*
 * Waits for a child process to exit and reaps it. pid -1 means any child.
 * Returns the child's pid and stores its POSIX wait status (decode with
 * WIFEXITED/WEXITSTATUS or WIFSIGNALED/WTERMSIG) in *status if non-NULL,
 * or returns -ECHILD if the caller has no matching child. While waiting, the
 * caller yields (HW2) or blocks (HW3+).
 */
pid_t task_waitpid(pid_t pid, int *status);

/* Returns the current task's process ID (tgid). */
pid_t task_current_pid(void);

/* [student, HW7] Gets / sets the current process's working directory inode
   (initialized to FS_ROOT_INODE = 1, inherited by spawn/fork, shared by
   sibling pthreads in the same process). */
uint32_t task_current_cwd(void);
void task_set_cwd(uint32_t ino);

#endif
