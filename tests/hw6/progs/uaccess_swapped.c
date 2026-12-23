/*
 * User module: verifies uaccess transparently faults in both swapped-out pages
 * and untouched lazy sbrk() pages during read()/write(), while still returning
 * -EFAULT for kernel VAs and addresses beyond the program break.
 */
#include <errno.h>
#include <kernel/program.h>
#include <stdint.h>
#include <unistd.h>
#include <util/string.h>

static int uaccess_swapped_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    char *base = sbrk(10 * 4096);
    if (base == (void *)-1) {
        return 1;
    }

    /* Populate page 0, then touch pages 1..7 so page 0 is evicted to swap. */
    const char *msg = "SWAPPED_PAYLOAD!";
    memcpy(base, msg, 16);
    for (int p = 1; p <= 7; ++p) {
        base[p * 4096] = (char)p;
    }

    int fds[2] = {-1, -1};
    if (pipe(fds) != 0) {
        return 2;
    }

    /* write() reads from swapped-out page 0 via copy_from_user(). */
    if (write(fds[1], base, 16) != 16) {
        return 3;
    }

    /* read() writes into untouched lazy sbrk page 9 via copy_to_user(). */
    char *lazy_dst = base + 9 * 4096;
    if (read(fds[0], lazy_dst, 16) != 16) {
        return 4;
    }
    if (memcmp(lazy_dst, msg, 16) != 0) {
        return 5;
    }

    /* Truly invalid pointers still return -EFAULT. */
    if (write(fds[1], (const void *)(uintptr_t)0xc0007000u, 8) != -EFAULT) {
        return 6;
    }
    if (write(fds[1], base + 10 * 4096, 8) != -EFAULT) {
        return 7;
    }

    close(fds[0]);
    close(fds[1]);
    return 0;
}

PROGRAM(uaccess_swapped, uaccess_swapped_main);
