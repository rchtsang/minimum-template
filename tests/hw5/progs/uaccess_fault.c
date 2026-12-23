/*
 * User module: verifies that syscalls validate user pointers via uaccess and
 * return -EFAULT for kernel VAs, MMIO VAs, unmapped NULL, and read-only pages.
 */
#include <errno.h>
#include <kernel/program.h>
#include <spawn.h>
#include <stdint.h>
#include <unistd.h>

static const char ro_data[16] = "read-only-page!";
static const int ro_ints[2] = {1, 2};

static int uaccess_fault_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    /* Reading from invalid user pointers via write(). */
    if (write(1, (const void *)(uintptr_t)0xc0007000u, 16) != -EFAULT) {
        return 1;
    }
    if (write(1, (const void *)(uintptr_t)0xf0004000u, 4) != -EFAULT) {
        return 2;
    }
    if (write(1, NULL, 4) != -EFAULT) {
        return 3;
    }

    /* Writing to invalid user pointers via pipe() and read(). */
    if (pipe((int *)(uintptr_t)0xc0007000u) != -EFAULT) {
        return 4;
    }
    if (pipe((int *)(uintptr_t)ro_ints) != -EFAULT) {
        return 5;
    }

    int p[2] = {-1, -1};
    if (pipe(p) != 0) {
        return 6;
    }
    if (write(p[1], "0123456789abcdef", 16) != 16) {
        return 7;
    }
    close(p[1]);
    if (read(p[0], (void *)(uintptr_t)0xc0007000u, 4) != -EFAULT) {
        return 8;
    }
    if (read(p[0], (void *)(uintptr_t)ro_data, 4) != -EFAULT) {
        return 9;
    }
    if (read(p[0], NULL, 4) != -EFAULT) {
        return 10;
    }
    close(p[0]);

    /* Invalid strings passed to spawn() and execv(). */
    if (spawn((const char *)(uintptr_t)0xc0007000u, NULL) != -EFAULT) {
        return 11;
    }
    if (spawn(NULL, NULL) != -EFAULT) {
        return 12;
    }
    if (execv((const char *)(uintptr_t)0xc0007000u, NULL) != -EFAULT) {
        return 13;
    }

    return 0;
}

PROGRAM(uaccess_fault, uaccess_fault_main);
