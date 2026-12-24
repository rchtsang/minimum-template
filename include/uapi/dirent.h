/* Directory entry record returned when reading a directory fd. Since HW7. */
#ifndef UAPI_DIRENT_H
#define UAPI_DIRENT_H

#include <stdint.h>

#include <uapi/limits.h>

struct dirent {
    uint32_t d_ino;                 /* 0 = unused slot (skipped on read) */
    char d_name[NAME_MAX + 1];      /* NUL-terminated entry name */
};

_Static_assert(sizeof(struct dirent) == 32, "dirent size");

#endif
