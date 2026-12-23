/*
 * Kernel selftest: internal kernel threads (<kernel/kthread.h>).
 * Verifies creation, joining (via return and kthread_exit), joining an
 * already-exited kthread, error handling, and preemptive execution.
 */
#include <stddef.h>

#include <kernel/kthread.h>
#include <kernel/sched.h>
#include <kernel/selftest.h>
#include <kernel/timer.h>
#include <uapi/errno.h>

#define CHECK(cond, code)       \
    do {                        \
        if (!(cond)) {          \
            TEST_FAIL(code);    \
            return;             \
        }                       \
    } while (0)

static int return_arg(void *arg) {
    return (int)(uintptr_t)arg;
}

static int exit_early(void *arg) {
    kthread_exit((int)(uintptr_t)arg);
}

static volatile int counter_a;
static volatile int counter_b;

static int spin_counter(void *arg) {
    volatile int *counter = arg;
    uint32_t start = timer_now();
    while (timer_now() - start < 6u) {
        *counter = *counter + 1;
    }
    return 11;
}

void selftest(void) {
    int retval = 0;

    /* Normal return + join. */
    tid_t t1 = kthread_create(return_arg, (void *)42);
    CHECK(t1 > 1, 0x01);
    CHECK(kthread_join(t1, &retval) == 0 && retval == 42, 0x02);

    /* Joining again must fail (already reaped). */
    CHECK(kthread_join(t1, NULL) == -ESRCH, 0x03);

    /* Explicit kthread_exit(). */
    tid_t t2 = kthread_create(exit_early, (void *)77);
    CHECK(t2 > 1, 0x04);
    CHECK(kthread_join(t2, &retval) == 0 && retval == 77, 0x05);

    /* Joining an already-finished (zombie) kthread. */
    tid_t t3 = kthread_create(return_arg, (void *)99);
    CHECK(t3 > 1, 0x06);
    sched_sleep(3);
    CHECK(kthread_join(t3, &retval) == 0 && retval == 99, 0x07);

    /* Invalid join targets. */
    CHECK(kthread_join(9999, NULL) == -ESRCH, 0x08);
    CHECK(kthread_join(1, NULL) == -EINVAL, 0x09);   /* process 1 is not a kthread */

    /* Two CPU-bound kthreads both make progress under preemption. */
    counter_a = 0;
    counter_b = 0;
    tid_t ta = kthread_create(spin_counter, (void *)&counter_a);
    tid_t tb = kthread_create(spin_counter, (void *)&counter_b);
    CHECK(ta > 1 && tb > 1, 0x0a);
    CHECK(kthread_join(ta, &retval) == 0 && retval == 11, 0x0b);
    CHECK(kthread_join(tb, &retval) == 0 && retval == 11, 0x0c);
    CHECK(counter_a > 0 && counter_b > 0, 0x0d);

    TEST_PASS(0x305);
}
