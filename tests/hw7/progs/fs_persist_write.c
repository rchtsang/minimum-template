/* User module: writes a nested file before bcache_reset() + remount. */
#include <fcntl.h>
#include <kernel/program.h>
#include <sys/stat.h>
#include <unistd.h>

static int fs_persist_write_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    if (mkdir("/persist", 0) != 0) {
        return 1;
    }
    int fd = open("/persist/data.txt", O_WRONLY | O_CREAT | O_TRUNC);
    if (fd < 0) {
        return 2;
    }
    if (write(fd, "persisted-on-disk!", 18) != 18) {
        close(fd);
        return 3;
    }
    close(fd);
    return 0;
}

PROGRAM(fs_persist_write, fs_persist_write_main);
