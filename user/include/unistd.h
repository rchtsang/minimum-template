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

/* HW6: demand-paged process heap. */

/*
 * Adjusts the calling process's "program break" (the end of its heap segment,
 * initially page-aligned right above the loaded ELF segments) by `increment`
 * bytes, and returns the PREVIOUS break address on success or `(void *)-1` on
 * failure.
 *
 *   - `sbrk(0)` returns the current break without changing it.
 *   - `sbrk(+n)` grows the heap lazily: no physical frames are allocated until
 *     the program actually reads or writes each newly exposed page (which
 *     triggers a demand zero-fill page fault). Fails if the new break would
 *     exceed USER_HEAP_LIMIT.
 *   - `sbrk(-n)` shrinks the heap and immediately unmaps and frees any pages
 *     (and swap slots) that fall entirely above the new break. Fails if the
 *     new break would drop below the initial program break (`brk_base`).
 *
 * ```c compile
 * #include <stdint.h>
 * static int heap_grow_and_shrink(void) {
 *     void *base = sbrk(4096);
 *     if (base == (void *)-1) {
 *         return -1;
 *     }
 *     ((char *)base)[0] = 42;      // faults in a zeroed page on first touch
 *     if (sbrk(-4096) == (void *)-1) {
 *         return -1;
 *     }
 *     return 0;
 * }
 * ```
 */
void *sbrk(intptr_t increment);

/* HW7: filesystem (nested directories and per-process working directory). */

/* Removes regular file `path` (POSIX deferred reclaim if still open). */
int unlink(const char *path);

/* Removes empty directory `path` (only "." and ".." entries). */
int rmdir(const char *path);

/* Changes the calling process's working directory to `path`. */
int chdir(const char *path);

/* Writes the canonical NUL-terminated working directory path into `buf`
   (length `len` bytes) and returns its length (excluding NUL), or -ERANGE
   if `len` is too small. */
long getcwd(char *buf, size_t len);

#endif
