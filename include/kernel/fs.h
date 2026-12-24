/*
 * Filesystem (`MINF`) on block unit 0 (BLOCK_UNIT_FS) and supplied write-back
 * block cache. Since HW7.
 *
 * ON-DISK LAYOUT (512-byte blocks)
 * --------------------------------
 *   Block 0:            struct fs_superblock (magic = FS_MAGIC = "MINF")
 *   bitmap_start..:     free-block bitmap (1 bit per block, LSB-first; 1 = used)
 *   inode_start..:      inode table (struct fs_inode, 64 bytes each, 8 per block)
 *                       inode 0 is reserved/unused; inode 1 is root directory "/"
 *   data_start..:       file and directory data blocks
 *
 * Each inode has FS_DIRECT_BLOCKS (12) direct block pointers (6 KiB) plus 1
 * single-indirect block holding 128 uint32_t block pointers (+64 KiB = 70 KiB
 * max file size). Directory data is an array of 32-byte struct fs_dirent
 * records (inode == 0 means unused slot); every directory contains "." and "..".
 *
 * ```c compile
 * #include <stddef.h>
 * static int read_superblock_magic(uint32_t *out_magic) {
 *     struct fs_superblock *sb = bcache_get(0);
 *     if (sb == NULL) {
 *         return -1;
 *     }
 *     *out_magic = sb->magic;
 *     bcache_put(0);
 *     return 0;
 * }
 * ```
 */
#ifndef KERNEL_FS_H
#define KERNEL_FS_H

#include <stddef.h>
#include <stdint.h>

#include <kernel/file.h>
#include <uapi/dirent.h>
#include <uapi/stat.h>

/* On-disk format (512-byte blocks). [supplied spec; scripts/mkfs.py supplied] */
#define FS_BLOCK_SIZE        512u
#define FS_MAGIC             UINT32_C(0x4d494e46)   /* "MINF" */
#define FS_NAME_MAX          28u                    /* NAME_MAX + NUL */
#define FS_DIRECT_BLOCKS     12u
#define FS_INDIRECT_PTRS     (FS_BLOCK_SIZE / sizeof(uint32_t))  /* 128 */
#define FS_MAX_FILE_BLOCKS   (FS_DIRECT_BLOCKS + FS_INDIRECT_PTRS)
#define FS_ROOT_INODE        1u

struct fs_superblock {      /* block 0 */
    uint32_t magic;
    uint32_t block_count;
    uint32_t inode_count;
    uint32_t bitmap_start;  /* free-block bitmap */
    uint32_t inode_start;
    uint32_t data_start;
};

struct fs_inode {           /* 64 bytes, 8 per block */
    uint32_t type;          /* 0 free, S_IFREG (1), or S_IFDIR (2) */
    uint32_t size;
    uint32_t direct[FS_DIRECT_BLOCKS];
    uint32_t indirect;
    uint32_t reserved;
};

struct fs_dirent {          /* 32 bytes, 16 per block; inode 0 = unused */
    uint32_t inode;
    char name[FS_NAME_MAX];
};

_Static_assert(sizeof(struct fs_inode) == 64, "fs_inode size");
_Static_assert(sizeof(struct fs_dirent) == 32, "fs_dirent size");

/* [supplied in lib/bcache.c] Write-back block cache over BLOCK_UNIT_FS (unit 0). */
void *bcache_get(uint32_t block);   /* returns pinned 512-byte buffer, or NULL on error */
void bcache_dirty(uint32_t block);  /* marks cached block dirty for write-back */
void bcache_put(uint32_t block);    /* unpins cached block */
int bcache_flush(void);             /* writes back all dirty blocks; returns 0 or -EIO */
int bcache_reset(void);             /* flushes dirty blocks and drops unpinned cache entries */

/* [student HW7, guided skeleton in kernel/fs/fs.c] */
int fs_mount(void);
int fs_open(const char *path, int flags, struct file **out);
int fs_unlink(const char *path);
int fs_mkdir(const char *path);
int fs_rmdir(const char *path);
int fs_chdir(const char *path);
long fs_getcwd(char *buf, size_t len);
int fs_stat(const char *path, struct stat *st);

#endif
