/*
 * User module: exercises open (O_CREAT, O_TRUNC, O_RDONLY, O_WRONLY, O_RDWR),
 * read, write, stat, unlink, POSIX deferred unlink reclamation, and core errors.
 */
#include <errno.h>
#include <fcntl.h>
#include <kernel/program.h>
#include <sys/stat.h>
#include <unistd.h>
#include <util/string.h>

static int fs_basic_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    /* Missing file fails without O_CREAT. */
    if (open("/missing.txt", O_RDONLY) != -ENOENT) {
        return 1;
    }

    /* Create, write, check mode enforcement, close. */
    int fd = open("/hello.txt", O_WRONLY | O_CREAT | O_TRUNC);
    if (fd < 0) {
        return 2;
    }
    char dummy[4];
    if (read(fd, dummy, sizeof dummy) != -EBADF) {
        return 3;
    }
    const char *msg = "hello filesystem!";
    size_t msg_len = strlen(msg);
    if (write(fd, msg, msg_len) != (ssize_t)msg_len) {
        return 4;
    }
    if (close(fd) != 0) {
        return 5;
    }

    /* stat() reports regular file and exact byte size. */
    struct stat st;
    if (stat("/hello.txt", &st) != 0 || st.st_mode != S_IFREG || st.st_size != msg_len) {
        return 6;
    }

    /* Read back and reject write on O_RDONLY fd. */
    fd = open("/hello.txt", O_RDONLY);
    if (fd < 0) {
        return 7;
    }
    if (write(fd, "x", 1) != -EBADF) {
        return 8;
    }
    char buf[64];
    ssize_t got = read(fd, buf, sizeof buf);
    if (got != (ssize_t)msg_len || memcmp(buf, msg, msg_len) != 0) {
        return 9;
    }
    if (read(fd, buf, sizeof buf) != 0) {
        return 10; /* EOF */
    }
    close(fd);

    /* O_TRUNC resets size to 0 and writes new content. */
    fd = open("/hello.txt", O_RDWR | O_TRUNC);
    if (fd < 0) {
        return 11;
    }
    if (write(fd, "short", 5) != 5) {
        return 12;
    }
    close(fd);
    if (stat("/hello.txt", &st) != 0 || st.st_size != 5u) {
        return 13;
    }

    /* POSIX deferred unlink: open fd keeps reading even after unlink(). */
    fd = open("/hello.txt", O_RDONLY);
    if (fd < 0) {
        return 14;
    }
    if (unlink("/hello.txt") != 0) {
        return 15;
    }
    /* Path is immediately gone. */
    if (stat("/hello.txt", &st) != -ENOENT || open("/hello.txt", O_RDONLY) != -ENOENT) {
        return 16;
    }
    /* Existing open fd still reads intact data until closed. */
    got = read(fd, buf, sizeof buf);
    if (got != 5 || memcmp(buf, "short", 5) != 0) {
        return 17;
    }
    close(fd);

    return 0;
}

PROGRAM(fs_basic, fs_basic_main);
