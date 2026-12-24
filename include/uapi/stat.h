/* File status returned by stat(). Since HW7. */
#ifndef UAPI_STAT_H
#define UAPI_STAT_H

#include <stdint.h>

#define S_IFREG 1u
#define S_IFDIR 2u

struct stat {
    uint32_t st_ino;
    uint32_t st_size;
    uint32_t st_mode;   /* S_IFREG or S_IFDIR */
};

#endif
