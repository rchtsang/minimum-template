/*
 * Kernel selftest: sleeping synchronization primitives (<kernel/sync.h>)
 * exercised concurrently by HW3 internal kernel threads (<kernel/kthread.h>):
 *   1. mutex mutual exclusion under contention + preemption
 *   2. counting semaphore concurrency limit (max 2 of 4 kthreads inside)
 *   3. condvar bounded producer-consumer queue (cond_wait, signal, broadcast)
 */
#include <stddef.h>

#include <kernel/kthread.h>
#include <kernel/sched.h>
#include <kernel/selftest.h>
#include <kernel/sync.h>

#define CHECK(cond, code)       \
    do {                        \
        if (!(cond)) {          \
            TEST_FAIL(code);    \
            return;             \
        }                       \
    } while (0)

/* ---- 1. mutex ---- */

static struct mutex mtx;
static volatile int shared_sum;
static volatile int in_cs;
static volatile int cs_violation;

static int mutex_worker(void *arg) {
    (void)arg;
    for (int i = 0; i < 40; ++i) {
        mutex_lock(&mtx);
        if (in_cs != 0) {
            cs_violation = 1;
        }
        in_cs = 1;
        int v = shared_sum;
        sched_yield();
        shared_sum = v + 1;
        in_cs = 0;
        mutex_unlock(&mtx);
    }
    return 0;
}

/* ---- 2. semaphore ---- */

static struct semaphore sem;
static struct mutex sem_stat_mtx;
static volatile int active_holders;
static volatile int max_holders;
static volatile int sem_completed;

static int sem_worker(void *arg) {
    (void)arg;
    for (int i = 0; i < 6; ++i) {
        semaphore_down(&sem);
        mutex_lock(&sem_stat_mtx);
        active_holders = active_holders + 1;
        if (active_holders > max_holders) {
            max_holders = active_holders;
        }
        mutex_unlock(&sem_stat_mtx);

        sched_sleep(1);

        mutex_lock(&sem_stat_mtx);
        active_holders = active_holders - 1;
        sem_completed = sem_completed + 1;
        mutex_unlock(&sem_stat_mtx);
        semaphore_up(&sem);
    }
    return 0;
}

/* ---- 3. condvar producer-consumer ---- */

#define QCAP 4
static struct mutex q_mtx;
static struct condvar q_not_full;
static struct condvar q_not_empty;
static int q_buf[QCAP];
static int q_head, q_tail, q_count;

static int producer(void *arg) {
    int count = (int)(uintptr_t)arg;
    for (int i = 1; i <= count; ++i) {
        mutex_lock(&q_mtx);
        while (q_count == QCAP) {
            cond_wait(&q_not_full, &q_mtx);
        }
        q_buf[q_tail] = i;
        q_tail = (q_tail + 1) % QCAP;
        q_count += 1;
        cond_signal(&q_not_empty);
        mutex_unlock(&q_mtx);
    }
    return 0;
}

static int consumer(void *arg) {
    int count = (int)(uintptr_t)arg;
    int sum = 0;
    for (int i = 0; i < count; ++i) {
        mutex_lock(&q_mtx);
        while (q_count == 0) {
            cond_wait(&q_not_empty, &q_mtx);
        }
        sum += q_buf[q_head];
        q_head = (q_head + 1) % QCAP;
        q_count -= 1;
        cond_broadcast(&q_not_full);
        mutex_unlock(&q_mtx);
    }
    return sum;
}

void selftest(void) {
    /* Part 1: mutex */
    mutex_init(&mtx);
    shared_sum = 0;
    in_cs = 0;
    cs_violation = 0;
    tid_t mt[4];
    for (int i = 0; i < 4; ++i) {
        mt[i] = kthread_create(mutex_worker, NULL);
        CHECK(mt[i] > 1, 0x01 + i);
    }
    for (int i = 0; i < 4; ++i) {
        CHECK(kthread_join(mt[i], NULL) == 0, 0x10 + i);
    }
    CHECK(cs_violation == 0 && shared_sum == 160, 0x15);

    /* Part 2: counting semaphore (capacity 2 across 4 threads) */
    semaphore_init(&sem, 2);
    mutex_init(&sem_stat_mtx);
    active_holders = 0;
    max_holders = 0;
    sem_completed = 0;
    tid_t st[4];
    for (int i = 0; i < 4; ++i) {
        st[i] = kthread_create(sem_worker, NULL);
        CHECK(st[i] > 1, 0x20 + i);
    }
    for (int i = 0; i < 4; ++i) {
        CHECK(kthread_join(st[i], NULL) == 0, 0x30 + i);
    }
    CHECK(active_holders == 0 && max_holders == 2 && sem_completed == 24, 0x35);

    /* Part 3: condvar producer-consumer (sum 1..30 = 465) */
    mutex_init(&q_mtx);
    cond_init(&q_not_full);
    cond_init(&q_not_empty);
    q_head = q_tail = q_count = 0;
    tid_t tp = kthread_create(producer, (void *)30);
    tid_t tc = kthread_create(consumer, (void *)30);
    CHECK(tp > 1 && tc > 1, 0x40);
    int total = 0;
    CHECK(kthread_join(tp, NULL) == 0, 0x41);
    CHECK(kthread_join(tc, &total) == 0 && total == 465, 0x42);

    TEST_PASS(0x401);
}
