/*
 * Directory entries for programs. Since HW7.
 *
 * Open a directory with open(path, O_RDONLY) and read() whole struct dirent
 * records from it (unused slots with d_ino == 0 are skipped; read() returns 0
 * at the end of the directory):
 *
 * ```c compile
 * #include <fcntl.h>
 * #include <unistd.h>
 * static int count_entries(const char *path) {
 *     int fd = open(path, O_RDONLY);
 *     if (fd < 0) {
 *         return fd;
 *     }
 *     struct dirent de;
 *     int count = 0;
 *     while (read(fd, &de, sizeof de) == (ssize_t)sizeof de) {
 *         ++count;
 *     }
 *     close(fd);
 *     return count;
 * }
 * ```
 */
#ifndef DIRENT_H
#define DIRENT_H

#include <uapi/dirent.h>

#endif
