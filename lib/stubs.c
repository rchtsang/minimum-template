/*
 * Weak default stubs for student-implemented kernel hooks [supplied].
 *
 * Define the corresponding function anywhere under kernel/ and the linker
 * automatically selects your definition over these defaults.
 */
#include <kernel/file.h>
#include <kernel/irq.h>
#include <kernel/kthread.h>
#include <kernel/main.h>
#include <kernel/panic.h>
#include <kernel/pthread.h>
#include <kernel/sched.h>
#include <kernel/sync.h>
#include <kernel/syscall.h>
#include <kernel/uaccess.h>
#include <platform/trap.h>

__attribute__((weak)) void kernel_main(const struct boot_info *boot_info) {
    (void)boot_info;
    panic("kernel_main: not implemented");
}

__attribute__((weak)) void irq_handler(void) {
    panic("irq_handler: not implemented");
}

/* Overridden in HW2 to dispatch system calls from user/lib/syscalls.c. */
__attribute__((weak)) long syscall_dispatch(long number, long a0, long a1,
                                            long a2, long a3) {
    (void)number;
    (void)a0;
    (void)a1;
    (void)a2;
    (void)a3;
    panic("syscall_dispatch: not implemented");
}

/* Overridden in HW2 (plain copy) and HW5 (validated user-VA copy). */
__attribute__((weak)) int copy_from_user(void *dst, const void *user_src, size_t len) {
    (void)dst;
    (void)user_src;
    (void)len;
    panic("copy_from_user: not implemented");
}

__attribute__((weak)) int copy_to_user(void *user_dst, const void *src, size_t len) {
    (void)user_dst;
    (void)src;
    (void)len;
    panic("copy_to_user: not implemented");
}

__attribute__((weak)) int copy_string_from_user(char *dst, const char *user_src,
                                                size_t max) {
    (void)dst;
    (void)user_src;
    (void)max;
    panic("copy_string_from_user: not implemented");
}

/* Overridden in HW2/HW3 for cooperative and preemptive scheduling. */
__attribute__((weak)) void sched_yield(void) {
    panic("sched_yield: not implemented");
}

__attribute__((weak)) void sched_tick(void) {
    panic("sched_tick: not implemented");
}

__attribute__((weak)) void sched_preempt_pending(void) {
}

__attribute__((weak)) void sched_sleep(uint32_t ticks) {
    (void)ticks;
    panic("sched_sleep: not implemented");
}

__attribute__((weak)) void sched_block(struct waitq *waitq) {
    (void)waitq;
    panic("sched_block: not implemented");
}

__attribute__((weak)) void sched_wake_one(struct waitq *waitq) {
    (void)waitq;
    panic("sched_wake_one: not implemented");
}

__attribute__((weak)) void sched_wake_all(struct waitq *waitq) {
    (void)waitq;
    panic("sched_wake_all: not implemented");
}

/* Overridden in HW3 for internal kernel threads. */
__attribute__((weak)) tid_t kthread_create(kthread_fn_t fn, void *arg) {
    (void)fn;
    (void)arg;
    panic("kthread_create: not implemented");
}

__attribute__((weak)) int kthread_join(tid_t tid, int *retval) {
    (void)tid;
    (void)retval;
    panic("kthread_join: not implemented");
}

__attribute__((weak)) void kthread_exit(int retval) {
    (void)retval;
    panic("kthread_exit: not implemented");
}

/* Overridden in HW4 for sleeping synchronization, files/pipes, and pthreads. */
__attribute__((weak)) void mutex_init(struct mutex *m) {
    (void)m;
    panic("mutex_init: not implemented");
}

__attribute__((weak)) void mutex_lock(struct mutex *m) {
    (void)m;
    panic("mutex_lock: not implemented");
}

__attribute__((weak)) void mutex_unlock(struct mutex *m) {
    (void)m;
    panic("mutex_unlock: not implemented");
}

__attribute__((weak)) void semaphore_init(struct semaphore *s, unsigned value) {
    (void)s;
    (void)value;
    panic("semaphore_init: not implemented");
}

__attribute__((weak)) void semaphore_down(struct semaphore *s) {
    (void)s;
    panic("semaphore_down: not implemented");
}

__attribute__((weak)) void semaphore_up(struct semaphore *s) {
    (void)s;
    panic("semaphore_up: not implemented");
}

__attribute__((weak)) void cond_init(struct condvar *c) {
    (void)c;
    panic("cond_init: not implemented");
}

__attribute__((weak)) void cond_wait(struct condvar *c, struct mutex *m) {
    (void)c;
    (void)m;
    panic("cond_wait: not implemented");
}

__attribute__((weak)) void cond_signal(struct condvar *c) {
    (void)c;
    panic("cond_signal: not implemented");
}

__attribute__((weak)) void cond_broadcast(struct condvar *c) {
    (void)c;
    panic("cond_broadcast: not implemented");
}

__attribute__((weak)) struct fd_table *task_fd_table(void) {
    panic("task_fd_table: not implemented");
}

__attribute__((weak)) struct file *console_file(void) {
    panic("console_file: not implemented");
}

__attribute__((weak)) int pipe_create(struct fd_table *table, int fds[2]) {
    (void)table;
    (void)fds;
    panic("pipe_create: not implemented");
}

__attribute__((weak)) tid_t task_pthread_create(
    void (*entry)(void *(*)(void *), void *),
    void *(*start_routine)(void *), void *arg) {
    (void)entry;
    (void)start_routine;
    (void)arg;
    panic("task_pthread_create: not implemented");
}

__attribute__((weak)) int task_pthread_join(tid_t tid, void **retval) {
    (void)tid;
    (void)retval;
    panic("task_pthread_join: not implemented");
}

__attribute__((weak)) void task_pthread_exit(void *retval) {
    (void)retval;
    panic("task_pthread_exit: not implemented");
}

__attribute__((weak)) tid_t task_current_tid(void) {
    panic("task_current_tid: not implemented");
}

/* Overridden in HW5 to handle user-mode system calls (svc #0). */
__attribute__((weak)) void svc_handler(struct trap_frame *frame) {
    platform_exception(frame);
}

/* Overridden in HW5/HW6 to handle user-mode prefetch and data aborts. */
__attribute__((weak)) void abort_handler(struct trap_frame *frame) {
    platform_exception(frame);
}
