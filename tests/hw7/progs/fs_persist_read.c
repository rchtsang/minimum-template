/* User module: verifies file contents survive bcache_reset() and fs_mount(). */
#include <fcntl.h>
#include <kernel/program.h>
#include <sys/stat.h>
#include <unistd.h>
#include <util/string.h>

static int fs_persist_read_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    struct stat st;
    if (stat("/persist/data.txt", &st) != 0 || st.st_mode != S_IFREG || st.st_size != 18u) {
        return 1;
    }
    int fd = open("/persist/data.txt", O_RDONLY);
    if (fd < 0) {
        return 2;
    }
    char buf[32];
    ssize_t n = read(fd, buf, sizeof buf);
    close(fd);
    if (n != 18 || memcmp(buf, "persisted-on-disk!", 18) != 0) {
        return 3;
    }
    return 0;
}

PROGRAM(fs_persist_read, fs_persist_read_main);
