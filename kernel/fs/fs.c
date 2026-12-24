/*
 * MINF filesystem implementation (fill-in-the-blank student skeleton, HW7).
 *
 * Once released on hw7, this file belongs to you—edit freely. See
 * <kernel/fs.h> and docs/contract.md for the exact on-disk layout, POSIX
 * semantics, and required error codes.
 *
 * OVERVIEW
 * --------
 *   - Block cache (<kernel/fs.h>, supplied in lib/bcache.c):
 *       Always pair every `bcache_get(blk)` with `bcache_put(blk)` (and call
 *       `bcache_dirty(blk)` before `bcache_put(blk)` whenever you modify it).
 *       There are 16 cache slots, so avoid pinning more than a few blocks at
 *       a time (read/update an inode, unpin it, then pin the data block).
 *   - Block mapping (`bmap`):
 *       Logical blocks 0..11 map to `inode.direct[0..11]`.
 *       Logical blocks 12..139 map to `indirect_table[logical - 12]` inside
 *       block `inode.indirect` (128 uint32_t pointers).
 *   - Path resolution:
 *       Paths starting with '/' begin at FS_ROOT_INODE (1); relative paths
 *       begin at `task_current_cwd()`. Split on '/', ignoring consecutive '/'.
 *       Reject component names longer than NAME_MAX (27) with -ENAMETOOLONG
 *       and non-directory intermediate components with -ENOTDIR.
 *   - Deferred unlink reclamation (POSIX semantics):
 *       Keep an in-memory per-inode open-file reference count (`open_refs[]`)
 *       and an `unlinked[]` flag. `fs_unlink()` immediately removes the
 *       directory entry so path lookups return -ENOENT, but if `open_refs[ino]`
 *       is still > 0, it sets `unlinked[ino] = true` instead of freeing the
 *       inode and data blocks. When the final open `struct file` referencing
 *       that inode closes (`open_refs[ino]` hits 0) and `unlinked[ino]` is set,
 *       reclaim all direct/indirect/data blocks and zero the on-disk inode.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <kernel/file.h>
#include <kernel/fs.h>
#include <kernel/panic.h>
#include <kernel/sync.h>
#include <kernel/task.h>
#include <uapi/errno.h>
#include <uapi/fcntl.h>
#include <uapi/limits.h>
#include <util/string.h>

int fs_mount(void) {
    /*
     * Steps:
     *   1. Read block 0 via bcache_get(0); return -EIO if NULL (no disk attached).
     *   2. Copy the superblock, bcache_put(0), and validate `magic == FS_MAGIC`
     *      and sane bounds (`bitmap_start < inode_start < data_start < block_count`,
     *      `inode_count >= 2`). Return -EINVAL if invalid.
     *   3. Initialize your filesystem mutex, open_refs/unlinked tables, and mark
     *      the filesystem mounted. Return 0.
     * Note: kernel_main() calls fs_mount() at boot and ignores errors when no
     * disk is attached so HW1-HW6 tests keep working unchanged.
     */
    panic("fs_mount: not implemented");
}

int fs_open(const char *path, int flags, struct file **out) {
    /*
     * Steps:
     *   1. Validate mounted state and path. Resolve `path`:
     *        - If absent and (flags & O_CREAT) != 0: resolve parent directory,
     *          allocate a new S_IFREG inode, add the directory entry.
     *        - If absent and O_CREAT is not set: return -ENOENT.
     *   2. If target is S_IFDIR and ((flags & O_ACCMODE) != O_RDONLY ||
     *      (flags & O_TRUNC) != 0): return -EISDIR.
     *   3. If target is S_IFREG and (flags & O_TRUNC) != 0 (and writable):
     *      free its data/indirect blocks and set size = 0.
     *   4. Allocate per-open-file state `{ ino, offset = 0, flags }`, bump
     *      `open_refs[ino]`, wrap it in `file_create(&fs_file_ops, priv)` (or
     *      `fs_dir_ops` for directories), store in `*out`, and return 0.
     */
    (void)path;
    (void)flags;
    (void)out;
    panic("fs_open: not implemented");
}

int fs_unlink(const char *path) {
    /*
     * Steps:
     *   1. Resolve parent directory and final component name (reject ".", "..").
     *   2. Look up target inode: return -ENOENT if missing, -EISDIR if S_IFDIR.
     *   3. Clear the directory entry (`inode = 0`) and mark parent block dirty.
     *   4. If `open_refs[ino] == 0`, immediately free all data/indirect blocks
     *      and mark the inode free (`type = 0`). Otherwise set `unlinked[ino] = true`
     *      for deferred reclamation when the last open fd closes.
     */
    (void)path;
    panic("fs_unlink: not implemented");
}

int fs_mkdir(const char *path) {
    /*
     * Steps:
     *   1. Resolve parent directory and final component name; fail with
     *      -EEXIST if the name already exists in parent.
     *   2. Allocate a new S_IFDIR inode and one zeroed data block containing
     *      "." -> new_ino and ".." -> parent_ino (size = 2 * sizeof(fs_dirent)).
     *   3. Add `(new_ino, name)` to the parent directory and return 0.
     */
    (void)path;
    panic("fs_mkdir: not implemented");
}

int fs_rmdir(const char *path) {
    /*
     * Steps:
     *   1. Reject root "/", ".", and ".." (-EBUSY / -EINVAL).
     *   2. Resolve parent and target: -ENOENT if missing, -ENOTDIR if not S_IFDIR.
     *   3. Verify target directory contains ONLY "." and ".." (else -ENOTEMPTY)
     *      and is not currently open or the caller's cwd (else -EBUSY).
     *   4. Remove entry from parent, free target's blocks and inode, return 0.
     */
    (void)path;
    panic("fs_rmdir: not implemented");
}

int fs_chdir(const char *path) {
    /*
     * Steps:
     *   1. Resolve `path`: -ENOENT if missing, -ENOTDIR if not S_IFDIR.
     *   2. Call `task_set_cwd(ino)` and return 0.
     */
    (void)path;
    panic("fs_chdir: not implemented");
}

long fs_getcwd(char *buf, size_t len) {
    /*
     * Steps:
     *   1. Start at `cur = task_current_cwd()`. If `cur == FS_ROOT_INODE`,
     *      write "/" (requires len >= 2, else -ERANGE) and return 1.
     *   2. Repeatedly look up ".." in `cur` to get `parent`, scan `parent` for
     *      the dirent whose `inode == cur`, and record its name until reaching
     *      FS_ROOT_INODE.
     *   3. Reverse the collected names into `/a/b/c` in `buf` (returning
     *      -ERANGE if length + 1 > len), NUL-terminate, and return the length.
     */
    (void)buf;
    (void)len;
    panic("fs_getcwd: not implemented");
}

int fs_stat(const char *path, struct stat *st) {
    /*
     * Resolve `path` and populate st->st_ino, st->st_size, and st->st_mode
     * (S_IFREG or S_IFDIR). Return 0 or negative errno.
     */
    (void)path;
    (void)st;
    panic("fs_stat: not implemented");
}
