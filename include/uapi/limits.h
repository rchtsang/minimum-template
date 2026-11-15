/* System limits shared by the kernel and programs. */
#ifndef UAPI_LIMITS_H
#define UAPI_LIMITS_H

/* spawn()/execv() argument vectors: at most ARGV_MAX entries plus a NULL
   terminator, and at most ARG_BYTES_MAX bytes of strings in total. */
#define ARGV_MAX      16
#define ARG_BYTES_MAX 512

#define PATH_MAX 256    /* including the NUL */
#define NAME_MAX 27     /* one path component, excluding the NUL */
#define OPEN_MAX 16     /* file descriptors per process */

#endif
