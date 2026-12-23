/*
 * Program-side system call wrappers [supplied].
 *
 * Until HW5, programs are linked into the kernel and these call the kernel's
 * dispatcher directly. From HW5 they become `svc #0` stubs; program code does
 * not change.
 */
#include <kernel/panic.h>
#include <kernel/syscall.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

#define CALL(number, a0, a1, a2, a3) \
    syscall_dispatch((number), (long)(a0), (long)(a1), (long)(a2), (long)(a3))

ssize_t write(int fd, const void *buf, size_t len) {
    return CALL(SYS_WRITE, fd, buf, len, 0);
}

ssize_t read(int fd, void *buf, size_t len) {
    return CALL(SYS_READ, fd, buf, len, 0);
}

pid_t spawn(const char *name, char *const argv[]) {
    return (pid_t)CALL(SYS_SPAWN, name, argv, 0, 0);
}

void exit(int status) {
    CALL(SYS_EXIT, status, 0, 0, 0);
    panic("exit: SYS_EXIT returned");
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
