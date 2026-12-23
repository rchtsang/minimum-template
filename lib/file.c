/*
 * Open-file and file-descriptor-table helpers [supplied]. See <kernel/file.h>.
 *
 * Uses fixed static pools (FILE_MAX files, FD_TABLE_MAX tables) so HW4 works
 * cleanly before kmalloc() is introduced in HW5.
 */
#include <stdbool.h>
#include <stddef.h>

#include <kernel/file.h>
#include <kernel/irq.h>
#include <kernel/panic.h>
#include <uapi/errno.h>
#include <util/string.h>

static struct file file_pool[FILE_MAX];
static bool file_used[FILE_MAX];

static struct fd_table table_pool[FD_TABLE_MAX];
static bool table_used[FD_TABLE_MAX];

struct file *file_create(const struct file_ops *ops, void *priv) {
    if (ops == NULL) {
        return NULL;
    }
    uint32_t state = irq_save();
    for (unsigned i = 0; i < FILE_MAX; ++i) {
        if (!file_used[i]) {
            file_used[i] = true;
            file_pool[i].ops = ops;
            file_pool[i].priv = priv;
            file_pool[i].refs = 1u;
            irq_restore(state);
            return &file_pool[i];
        }
    }
    irq_restore(state);
    return NULL;
}

void file_get(struct file *file) {
    if (file == NULL) {
        return;
    }
    uint32_t state = irq_save();
    file->refs += 1u;
    irq_restore(state);
}

void file_put(struct file *file) {
    if (file == NULL) {
        return;
    }
    uint32_t state = irq_save();
    if (file->refs == 0u) {
        panic("file_put: refcount underflow");
    }
    file->refs -= 1u;
    bool last = (file->refs == 0u);
    irq_restore(state);

    if (last) {
        /* Call ops->close with IRQs restored so drivers may lock mutexes. */
        if (file->ops != NULL && file->ops->close != NULL) {
            file->ops->close(file);
        }
        state = irq_save();
        if (file >= &file_pool[0] && file < &file_pool[FILE_MAX]) {
            size_t idx = (size_t)(file - &file_pool[0]);
            memset(file, 0, sizeof *file);
            file_used[idx] = false;
        }
        irq_restore(state);
    }
}

void fd_table_init(struct fd_table *table) {
    memset(table, 0, sizeof *table);
    table->refs = 1u;
}

struct fd_table *fd_table_create(void) {
    uint32_t state = irq_save();
    for (unsigned i = 0; i < FD_TABLE_MAX; ++i) {
        if (!table_used[i]) {
            table_used[i] = true;
            fd_table_init(&table_pool[i]);
            irq_restore(state);
            return &table_pool[i];
        }
    }
    irq_restore(state);
    return NULL;
}

void fd_table_get(struct fd_table *table) {
    if (table == NULL) {
        return;
    }
    uint32_t state = irq_save();
    table->refs += 1u;
    irq_restore(state);
}

void fd_table_put(struct fd_table *table) {
    if (table == NULL) {
        return;
    }
    uint32_t state = irq_save();
    if (table->refs == 0u) {
        panic("fd_table_put: refcount underflow");
    }
    table->refs -= 1u;
    bool last = (table->refs == 0u);
    irq_restore(state);

    if (last) {
        for (int fd = 0; fd < FD_MAX; ++fd) {
            (void)fd_close(table, fd);
        }
        state = irq_save();
        if (table >= &table_pool[0] && table < &table_pool[FD_TABLE_MAX]) {
            size_t idx = (size_t)(table - &table_pool[0]);
            memset(table, 0, sizeof *table);
            table_used[idx] = false;
        }
        irq_restore(state);
    }
}

void fd_table_clone(struct fd_table *dst, const struct fd_table *src) {
    uint32_t state = irq_save();
    for (int fd = 0; fd < FD_MAX; ++fd) {
        struct file *f = src->slots[fd];
        dst->slots[fd] = f;
        if (f != NULL) {
            f->refs += 1u;
        }
    }
    irq_restore(state);
}

int fd_alloc(struct fd_table *table, struct file *file) {
    if (table == NULL || file == NULL) {
        return -EINVAL;
    }
    uint32_t state = irq_save();
    for (int fd = 0; fd < FD_MAX; ++fd) {
        if (table->slots[fd] == NULL) {
            table->slots[fd] = file;
            irq_restore(state);
            return fd;
        }
    }
    irq_restore(state);
    return -EMFILE;
}

struct file *fd_get(struct fd_table *table, int fd) {
    if (table == NULL || fd < 0 || fd >= FD_MAX) {
        return NULL;
    }
    uint32_t state = irq_save();
    struct file *f = table->slots[fd];
    irq_restore(state);
    return f;
}

int fd_close(struct fd_table *table, int fd) {
    if (table == NULL || fd < 0 || fd >= FD_MAX) {
        return -EBADF;
    }
    uint32_t state = irq_save();
    struct file *f = table->slots[fd];
    if (f == NULL) {
        irq_restore(state);
        return -EBADF;
    }
    table->slots[fd] = NULL;
    irq_restore(state);
    file_put(f);
    return 0;
}

int fd_dup2(struct fd_table *table, int oldfd, int newfd) {
    if (table == NULL || oldfd < 0 || oldfd >= FD_MAX ||
        newfd < 0 || newfd >= FD_MAX) {
        return -EBADF;
    }
    uint32_t state = irq_save();
    struct file *src = table->slots[oldfd];
    if (src == NULL) {
        irq_restore(state);
        return -EBADF;
    }
    if (oldfd == newfd) {
        irq_restore(state);
        return newfd;
    }
    struct file *prev = table->slots[newfd];
    src->refs += 1u;
    table->slots[newfd] = src;
    irq_restore(state);
    if (prev != NULL) {
        file_put(prev);
    }
    return newfd;
}
