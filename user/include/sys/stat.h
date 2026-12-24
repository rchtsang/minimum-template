/*
 * File status and directory creation. Since HW7.
 *
 * Return convention: negative errno on failure; there is no global errno.
 */
#ifndef SYS_STAT_H
#define SYS_STAT_H

#include <uapi/stat.h>
#include <uapi/types.h>

/* Queries inode number, size, and mode (S_IFREG or S_IFDIR) for `path`. */
int stat(const char *path, struct stat *st);

/* Creates an empty directory at `path` (containing "." and ".."); `mode` is ignored. */
int mkdir(const char *path, mode_t mode);

#endif
