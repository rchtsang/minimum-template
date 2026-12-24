/*
 * User module: writes and verifies a 12 KiB file (24 blocks: 12 direct + 12
 * single-indirect), unlinks it, and writes a second large file to verify
 * indirect and data block reclamation.
 */
#include <fcntl.h>
#include <kernel/program.h>
#include <stdint.h>
#include <sys/stat.h>
#include <unistd.h>

#define BIG_BLOCKS 24
#define BLOCK_BYTES 512
#define BIG_SIZE (BIG_BLOCKS * BLOCK_BYTES)

static int verify_big_file(const char *path, uint8_t seed) {
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC);
    if (fd < 0) {
        return 1;
    }
    uint8_t blk[BLOCK_BYTES];
    for (int b = 0; b < BIG_BLOCKS; ++b) {
        for (int i = 0; i < BLOCK_BYTES; ++i) {
            blk[i] = (uint8_t)((b * 31 + i * 7 + seed) & 0xff);
        }
        if (write(fd, blk, BLOCK_BYTES) != BLOCK_BYTES) {
            close(fd);
            return 2;
        }
    }
    close(fd);

    struct stat st;
    if (stat(path, &st) != 0 || st.st_size != BIG_SIZE) {
        return 3;
    }

    fd = open(path, O_RDONLY);
    if (fd < 0) {
        return 4;
    }
    for (int b = 0; b < BIG_BLOCKS; ++b) {
        size_t got = 0;
        while (got < BLOCK_BYTES) {
            ssize_t n = read(fd, blk + got, BLOCK_BYTES - got);
            if (n <= 0) {
                close(fd);
                return 5;
            }
            got += (size_t)n;
        }
        for (int i = 0; i < BLOCK_BYTES; ++i) {
            if (blk[i] != (uint8_t)((b * 31 + i * 7 + seed) & 0xff)) {
                close(fd);
                return 6;
            }
        }
    }
    uint8_t extra = 0;
    if (read(fd, &extra, 1) != 0) {
        close(fd);
        return 7;
    }
    close(fd);
    return 0;
}

static int fs_indirect_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    if (verify_big_file("/big1.bin", 1) != 0) {
        return 1;
    }
    if (unlink("/big1.bin") != 0) {
        return 2;
    }
    if (verify_big_file("/big2.bin", 9) != 0) {
        return 3;
    }
    if (unlink("/big2.bin") != 0) {
        return 4;
    }
    return 0;
}

PROGRAM(fs_indirect, fs_indirect_main);
