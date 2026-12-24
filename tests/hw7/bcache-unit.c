/*
 * Kernel selftest: supplied write-back block cache (bcache_get/dirty/put/flush/reset)
 * and mkfs.py superblock format on BLOCK_UNIT_FS (unit 0).
 */
#include <kernel/fs.h>
#include <kernel/selftest.h>
#include <util/string.h>

void selftest(void) {
    struct fs_superblock *sb = bcache_get(0u);
    TEST_REQUIRE(sb != NULL, 0x01);
    TEST_REQUIRE(sb->magic == FS_MAGIC, 0x02);
    TEST_REQUIRE(sb->block_count >= 32u && sb->inode_count >= 8u, 0x03);
    uint32_t scratch_blk = sb->block_count - 1u;
    bcache_put(0u);

    /* Write a pattern to the last block, flush + reset cache, read back from disk. */
    uint8_t *buf = bcache_get(scratch_blk);
    TEST_REQUIRE(buf != NULL, 0x04);
    for (unsigned i = 0u; i < FS_BLOCK_SIZE; ++i) {
        buf[i] = (uint8_t)((i * 7u + 3u) & 0xffu);
    }
    bcache_dirty(scratch_blk);
    bcache_put(scratch_blk);

    TEST_REQUIRE(bcache_reset() == 0, 0x05);

    uint8_t *verify = bcache_get(scratch_blk);
    TEST_REQUIRE(verify != NULL, 0x06);
    for (unsigned i = 0u; i < FS_BLOCK_SIZE; ++i) {
        TEST_REQUIRE(verify[i] == (uint8_t)((i * 7u + 3u) & 0xffu), 0x07);
    }
    memset(verify, 0, FS_BLOCK_SIZE);
    bcache_dirty(scratch_blk);
    bcache_put(scratch_blk);
    TEST_REQUIRE(bcache_flush() == 0, 0x08);

    TEST_PASS(0x701);
}
