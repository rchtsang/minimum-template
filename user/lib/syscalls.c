/*
 * Program-side system call wrappers [supplied].
 *
 * Standalone user ELF modules (compiled with -DMINIMUM_USER_MODULE from HW5)
 * trap into the kernel via `svc #0` through __syscall4(). Inline kernel
 * selftests (HW2-HW4 tests compiled into kernel.elf) call syscall_dispatch()
 * directly. Program source code is identical in both builds.
 */
#include <fcntl.h>
#include <semaphore.h>
#include <spawn.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <uapi/errno.h>
#include <uapi/syscall.h>
#include <unistd.h>

#ifdef MINIMUM_USER_MODULE
extern long __syscall4(long number, long a0, long a1, long a2, long a3);
#define CALL(number, a0, a1, a2, a3) \
    __syscall4((number), (long)(a0), (long)(a1), (long)(a2), (long)(a3))
#else
#include <kernel/panic.h>
#include <kernel/syscall.h>
#define CALL(number, a0, a1, a2, a3) \
    syscall_dispatch((number), (long)(a0), (long)(a1), (long)(a2), (long)(a3))
#endif

ssize_t write(int fd, const void *buf, size_t len) {
    return CALL(SYS_WRITE, fd, buf, len, 0);
}

ssize_t read(int fd, void *buf, size_t len) {
    return CALL(SYS_READ, fd, buf, len, 0);
}

pid_t spawn(const char *name, char *const argv[]) {
    return (pid_t)CALL(SYS_SPAWN, name, argv, 0, 0);
}

pid_t fork(void) {
    return (pid_t)CALL(SYS_FORK, 0, 0, 0, 0);
}

int execv(const char *name, char *const argv[]) {
    return (int)CALL(SYS_EXECV, name, argv, 0, 0);
}

void *sbrk(intptr_t increment) {
    long ret = CALL(SYS_SBRK, increment, 0, 0, 0);
    if (ret < 0) {
        return (void *)-1;
    }
    return (void *)(uintptr_t)ret;
}

void exit(int status) {
    CALL(SYS_EXIT, status, 0, 0, 0);
#ifdef MINIMUM_USER_MODULE
    for (;;) {
    }
#else
    panic("exit: SYS_EXIT returned");
#endif
}

void _exit(int status) {
    exit(status);
}

pid_t waitpid(pid_t pid, int *status, int options) {
    if (options != 0) {
        return -EINVAL;
    }
    return (pid_t)CALL(SYS_WAITPID, pid, status, 0, 0);
}

pid_t getpid(void) {
    return (pid_t)CALL(SYS_GETPID, 0, 0, 0, 0);
}

void yield(void) {
    CALL(SYS_YIELD, 0, 0, 0, 0);
}

void trace(uint32_t value) {
    CALL(SYS_TRACE, value, 0, 0, 0);
}

int sleep_ticks(uint32_t n) {
    return (int)CALL(SYS_SLEEP_TICKS, n, 0, 0, 0);
}

uint32_t ticks(void) {
    return (uint32_t)CALL(SYS_TICKS, 0, 0, 0, 0);
}

int close(int fd) {
    return (int)CALL(SYS_CLOSE, fd, 0, 0, 0);
}

int pipe(int fds[2]) {
    return (int)CALL(SYS_PIPE, fds, 0, 0, 0);
}

int dup2(int oldfd, int newfd) {
    return (int)CALL(SYS_DUP2, oldfd, newfd, 0, 0);
}

int sem_init(sem_t *sem, int pshared, unsigned value) {
    if (sem == NULL || pshared != 0) {
        return -EINVAL;
    }
    long handle = CALL(SYS_SEM_CREATE, value, 0, 0, 0);
    if (handle < 0) {
        return (int)handle;
    }
    sem->handle = (int)handle;
    return 0;
}

int sem_wait(sem_t *sem) {
    if (sem == NULL) {
        return -EINVAL;
    }
    return (int)CALL(SYS_SEM_WAIT, sem->handle, 0, 0, 0);
}

int sem_post(sem_t *sem) {
    if (sem == NULL) {
        return -EINVAL;
    }
    return (int)CALL(SYS_SEM_POST, sem->handle, 0, 0, 0);
}

int sem_destroy(sem_t *sem) {
    if (sem == NULL) {
        return -EINVAL;
    }
    int rc = (int)CALL(SYS_SEM_DESTROY, sem->handle, 0, 0, 0);
    if (rc == 0) {
        sem->handle = -1;
    }
    return rc;
}

int open(const char *path, int flags) {
    return (int)CALL(SYS_OPEN, path, flags, 0, 0);
}

int unlink(const char *path) {
    return (int)CALL(SYS_UNLINK, path, 0, 0, 0);
}

int stat(const char *path, struct stat *st) {
    return (int)CALL(SYS_STAT, path, st, 0, 0);
}

int mkdir(const char *path, mode_t mode) {
    (void)mode;
    return (int)CALL(SYS_MKDIR, path, 0, 0, 0);
}

int rmdir(const char *path) {
    return (int)CALL(SYS_RMDIR, path, 0, 0, 0);
}

int chdir(const char *path) {
    return (int)CALL(SYS_CHDIR, path, 0, 0, 0);
}

long getcwd(char *buf, size_t len) {
    return CALL(SYS_GETCWD, buf, len, 0, 0);
}
