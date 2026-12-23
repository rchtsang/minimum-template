/*
 * Open files and per-process file descriptor tables. Since HW4.
 *
 * `struct file` and `struct fd_table` (plus their pool/refcount helpers in
 * lib/file.c) are [supplied]. Each concrete file type (console, pipe, and
 * HW7 filesystem files) provides a `struct file_ops` implementation [student].
 *
 * LIFETIME AND REFCOUNTING
 * ------------------------
 * - Each open file description (`struct file`) has a reference count `refs`.
 *   dup2() and fd_table_clone() bump `refs` via file_get(); fd_close() and
 *   fd_table_put() drop `refs` via file_put(). When `refs` hits 0, file_put()
 *   invokes ops->close(file) (with IRQs restored, so close may take a mutex!)
 *   and frees the `struct file` slot.
 * - Each `struct fd_table` is also reference-counted (`refs`):
 *     * A new process (task_init / task_spawn / fork) gets its own table via
 *       fd_table_create() (populated via fd_table_clone() from its parent).
 *     * Sibling user pthreads share the process's table via fd_table_get().
 *     * On exit, every task calls fd_table_put(); when the last thread in the
 *       process exits, every open fd in the table is closed automatically.
 */
#ifndef KERNEL_FILE_H
#define KERNEL_FILE_H

#include <stddef.h>

#include <uapi/limits.h>

#define FD_MAX OPEN_MAX
#define FILE_MAX 64u
#define FD_TABLE_MAX 32u

struct file;

/* [student implements per file type] Operations on an open file. */
struct file_ops {
    /* Kernel buffers (syscall layer handles copy_from_user / copy_to_user). */
    long (*read)(struct file *file, void *buf, size_t len);
    long (*write)(struct file *file, const void *buf, size_t len);
    /* Called once when refs reaches 0 (with IRQs restored); may be NULL. */
    void (*close)(struct file *file);
};

/* [supplied] A reference-counted open file description. */
struct file {
    const struct file_ops *ops;
    void *priv;
    unsigned refs;
};

/* [supplied] A reference-counted per-process file descriptor table. */
struct fd_table {
    unsigned refs;
    struct file *slots[FD_MAX];
};

/* [supplied] Open-file pool and refcount helpers (lib/file.c). */
struct file *file_create(const struct file_ops *ops, void *priv);
void file_get(struct file *file);
void file_put(struct file *file);

/* [supplied] FD-table pool, refcount, and descriptor helpers (lib/file.c). */
struct fd_table *fd_table_create(void);
void fd_table_get(struct fd_table *table);
void fd_table_put(struct fd_table *table);
void fd_table_init(struct fd_table *table);
void fd_table_clone(struct fd_table *dst, const struct fd_table *src);
int fd_alloc(struct fd_table *table, struct file *file);   /* lowest free slot or -EMFILE */
struct file *fd_get(struct fd_table *table, int fd);       /* NULL if invalid */
int fd_close(struct fd_table *table, int fd);              /* 0 or -EBADF */
int fd_dup2(struct fd_table *table, int oldfd, int newfd); /* newfd or -EBADF */

/* [student, HW4] Returns the current task's fd table (NULL for kthreads). */
struct fd_table *task_fd_table(void);

/* [student, HW4] Creates a console file backed by <kernel/console.h> for fds 0-2. */
struct file *console_file(void);

/*
 * [student, HW4] Creates a bounded-buffer pipe and installs its read end in
 * fds[0] and write end in fds[1] of `table`. Returns 0 on success, or a
 * negative errno (-EMFILE if two slots are unavailable, -EAGAIN if the pipe
 * pool is exhausted) without leaking fds on failure.
 */
int pipe_create(struct fd_table *table, int fds[2]);

#endif
