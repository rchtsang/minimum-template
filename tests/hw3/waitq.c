/*
 * Kernel selftest: wait queues (<kernel/sched.h>).
 * Tests sched_block(), FIFO sched_wake_one(), and sched_wake_all() using
 * internal kernel threads.
 */
#include <stddef.h>

#include <kernel/irq.h>
#include <kernel/kthread.h>
#include <kernel/sched.h>
#include <kernel/selftest.h>

#define CHECK(cond, code)       \
    do {                        \
        if (!(cond)) {          \
            TEST_FAIL(code);    \
            return;             \
        }                       \
    } while (0)

static struct waitq wq;
static volatile int blocked;
static volatile int order[4];
static volatile int order_len;

static int waiter(void *arg) {
    int id = (int)(uintptr_t)arg;
    uint32_t state = irq_save();
    blocked = blocked + 1;
    sched_block(&wq);
    order[order_len] = id;
    order_len = order_len + 1;
    irq_restore(state);
    return id;
}

void selftest(void) {
    waitq_init(&wq);

    /* Part 1: sched_wake_one wakes exactly one waiter in FIFO order. */
    blocked = 0;
    order_len = 0;
    tid_t t[3];
    for (int i = 0; i < 3; ++i) {
        t[i] = kthread_create(waiter, (void *)(uintptr_t)(i + 1));
        CHECK(t[i] > 1, 0x01 + i);
        /* Let each kthread block in order before creating the next. */
        while (blocked < i + 1) {
            sched_yield();
        }
    }
    CHECK(order_len == 0, 0x05);

    sched_wake_one(&wq);
    sched_sleep(2);
    CHECK(order_len == 1 && order[0] == 1, 0x06);

    sched_wake_one(&wq);
    sched_sleep(2);
    CHECK(order_len == 2 && order[1] == 2, 0x07);

    sched_wake_one(&wq);
    for (int i = 0; i < 3; ++i) {
        int rv = 0;
        CHECK(kthread_join(t[i], &rv) == 0 && rv == i + 1, 0x10 + i);
    }
    CHECK(order_len == 3 && order[2] == 3, 0x14);

    /* Part 2: sched_wake_all wakes every waiter at once. */
    blocked = 0;
    order_len = 0;
    for (int i = 0; i < 3; ++i) {
        t[i] = kthread_create(waiter, (void *)(uintptr_t)(i + 10));
        CHECK(t[i] > 1, 0x20 + i);
    }
    while (blocked < 3) {
        sched_yield();
    }
    CHECK(order_len == 0, 0x24);

    sched_wake_all(&wq);
    for (int i = 0; i < 3; ++i) {
        int rv = 0;
        CHECK(kthread_join(t[i], &rv) == 0 && rv == i + 10, 0x30 + i);
    }
    CHECK(order_len == 3, 0x34);

    TEST_PASS(0x306);
}
