/*
 * Core process, I/O, and file descriptor calls. POSIX names and signatures.
 *
 * ```c compile
 * #include <sys/wait.h>
 * static int fork_and_exec(void) {
 *     pid_t pid = fork();
 *     if (pid == 0) {
 *         char *argv[] = {"hello", NULL};
 *         execv("hello", argv);
 *         _exit(127);
 *     }
 *     int status = 0;
 *     waitpid(pid, &status, 0);
 *     return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
 * }
 * ```
 */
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

/* Reads 1 to len bytes (or 0 on pipe/file EOF); blocks until data or EOF. */
ssize_t read(int fd, void *buf, size_t len);
/* Writes len bytes; returns bytes written or -errno (e.g. -EBADF, -EPIPE). */
ssize_t write(int fd, const void *buf, size_t len);
/* Process 1 is the initial kernel init task; children get increasing pids. */
pid_t getpid(void);
/* Ends the calling process with `status`. Returning from main does the same. */
void exit(int status) __attribute__((noreturn));
void _exit(int status) __attribute__((noreturn));
/* Emits a host-visible TRACE event (used by program tests). */
void trace(uint32_t value);

/* HW4: file descriptors and pipes. */

/* Closes open descriptor `fd`; returns 0 or -EBADF. */
int close(int fd);
/* Creates a pipe: fds[0] reads, fds[1] writes. Returns 0, -EMFILE, or -EAGAIN. */
int pipe(int fds[2]);
/* Duplicates `oldfd` onto `newfd` (closing `newfd` first if open). */
int dup2(int oldfd, int newfd);

/* HW5: virtual memory and user-mode processes. */

/* Eagerly clones the calling single-threaded process. Returns child pid in
   parent, 0 in child, -EINVAL if multi-threaded, or -EAGAIN/-ENOMEM. */
pid_t fork(void);

/* Replaces the calling single-threaded process image with packaged user module
   `name` and argument vector `argv` (preserving open fds). Only returns on
   error (-ENOENT, -E2BIG, -EFAULT, -EINVAL, -ENOMEM). */
int execv(const char *name, char *const argv[]);

#endif
