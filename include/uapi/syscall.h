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
    /* HW2: console, tasks, and trace */
    SYS_WRITE = 1,          /* write(fd, buf, len); fd 1/2 = console until HW4 adds fd tables */
    SYS_READ = 2,           /* read(fd, buf, len); fd 0 = console, blocks for >= 1 byte */
    SYS_SPAWN = 3,          /* spawn(name, argv) -> pid of a child running program `name` */
    SYS_EXIT = 4,           /* exit(status), never returns */
    SYS_WAITPID = 5,        /* waitpid(pid, &status, 0): pid -1 = any child; reaps it */
    SYS_GETPID = 6,
    SYS_YIELD = 7,
    SYS_TRACE = 8,          /* trace(value): emit a host-visible TRACE event for tests */
    /* HW3: time */
    SYS_SLEEP_TICKS = 9,    /* sleep_ticks(ticks) */
    SYS_TICKS = 10,         /* ticks() -> scheduler ticks since boot */
    /* HW4: synchronization, files, pipes, POSIX-style user threads */
    SYS_SEM_CREATE = 11,
    SYS_SEM_WAIT = 12,
    SYS_SEM_POST = 13,
    SYS_SEM_DESTROY = 14,
    SYS_CLOSE = 15,
    SYS_PIPE = 16,          /* pipe(int fds[2]): fds[0] read end, fds[1] write end */
    SYS_DUP2 = 17,
    SYS_PTHREAD_CREATE = 18,/* pthread_create trampoline(entry, fn, arg) -> tid */
    SYS_PTHREAD_JOIN = 19,  /* pthread_join(tid, &retval) */
    SYS_PTHREAD_EXIT = 20,  /* pthread_exit(retval) */
    SYS_GETTID = 21,        /* pthread_self() -> current thread tid */
    /* HW5: address spaces */
    SYS_FORK = 22,
    SYS_EXECV = 23,         /* execv(name, argv): replace image with packaged module `name` */
    /* HW6: memory */
    SYS_SBRK = 24,
    /* HW7: filesystem (nested directories; relative paths resolve from cwd) */
    SYS_OPEN = 25,          /* open(path, flags) */
    SYS_UNLINK = 26,        /* files only */
    SYS_STAT = 27,
    SYS_MKDIR = 28,
    SYS_RMDIR = 29,         /* empty directories only */
    SYS_CHDIR = 30,         /* per-process working directory; inherited by spawn/fork */
    SYS_GETCWD = 31,        /* getcwd(buf, len): absolute path, built by walking ".." */
    SYS_COUNT
};

#endif
