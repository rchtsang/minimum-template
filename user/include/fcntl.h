/*
 * File open interface. Since HW7.
 *
 * Return convention: like raw Linux syscalls, failure returns a negative errno
 * value (e.g. -ENOENT, -EISDIR, -ENOTDIR, -ENOSPC); there is no global errno.
 *
 * ```c compile
 * #include <unistd.h>
 * static int write_note(void) {
 *     int fd = open("/note.txt", O_WRONLY | O_CREAT | O_TRUNC);
 *     if (fd < 0) {
 *         return fd;
 *     }
 *     ssize_t n = write(fd, "hi\n", 3);
 *     close(fd);
 *     return n == 3 ? 0 : -1;
 * }
 * ```
 */
#ifndef FCNTL_H
#define FCNTL_H

#include <uapi/fcntl.h>

/* Opens a file or directory relative to cwd (or root if starting with '/'). */
int open(const char *path, int flags);

#endif
