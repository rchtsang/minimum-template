/*
 * System call numbers, stable for the whole OS lifetime. Unimplemented numbers
 * return -ENOSYS.
 *
 * Calling convention: before user mode exists (HW2-HW4), the program library
 * calls the kernel dispatcher directly. From HW5, it executes `svc #0` with
 * the number in r7, arguments in r0-r3, and the result in r0.
 */
#ifndef UAPI_SYSCALL_H
#define UAPI_SYSCALL_H

enum syscall_num {
    /* HW2: console and processes */
    SYS_WRITE = 1,      /* write(fd, buf, len); fd 1/2 = console until HW4 adds fd tables */
    SYS_READ = 2,       /* read(fd, buf, len); fd 0 = console, blocks for >= 1 byte */
    SYS_SPAWN = 3,      /* spawn(name, argv) -> pid of a child running program `name` */
    SYS_EXIT = 4,       /* exit(status), never returns */
    SYS_WAITPID = 5,       /* waitpid(pid, &status, 0): pid -1 = any child; reaps it */
    SYS_GETPID = 6,
    SYS_YIELD = 7,
    /* HW3: time */
    SYS_SLEEP_TICKS = 8,      /* sleep_ticks(ticks) */
    SYS_TICKS = 9,      /* ticks() -> scheduler ticks since boot */
    /* HW4: synchronization, files, pipes, threads */
    SYS_SEM_CREATE = 10,
    SYS_SEM_WAIT = 11,
    SYS_SEM_POST = 12,
    SYS_SEM_DESTROY = 13,
    SYS_CLOSE = 14,
    SYS_PIPE = 15,      /* pipe(int fds[2]): fds[0] read end, fds[1] write end */
    SYS_DUP2 = 16,
    SYS_THREAD_CREATE = 17, /* thread_create(fn, arg) -> tid */
    SYS_THREAD_JOIN = 18,   /* thread_join(tid, &retval) */
    SYS_THREAD_EXIT = 19,
    /* HW5: address spaces */
    SYS_FORK = 20,
    SYS_EXECV = 21,      /* execv(name, argv): replace the image with packaged module `name` */
    /* HW6: memory */
    SYS_SBRK = 22,
    /* HW7: filesystem (nested directories; relative paths resolve from the working directory) */
    SYS_OPEN = 23,      /* open(path, flags) */
    SYS_UNLINK = 24,    /* files only */
    SYS_STAT = 25,
    SYS_MKDIR = 26,
    SYS_RMDIR = 27,     /* empty directories only */
    SYS_CHDIR = 28,     /* per-process working directory; inherited by spawn/fork */
    SYS_GETCWD = 29,    /* getcwd(buf, len): absolute path, built by walking ".." */
    SYS_COUNT
};

#endif
