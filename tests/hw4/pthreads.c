/*
 * Program-API test: POSIX-style user pthreads (<pthread.h>).
 * Verifies pthread_create, pthread_join (return & pthread_exit), pthread_self
 * vs getpid, error codes, and per-process PTHREADS_PER_PROC_MAX limit.
 */
#include <errno.h>
#include <kernel/program.h>
#include <kernel/selftest.h>
#include <pthread.h>
#include <spawn.h>
#include <sys/wait.h>
#include <test.h>
#include <unistd.h>

struct thread_info {
    pid_t seen_pid;
    pthread_t seen_tid;
    int value;
};

static void *worker_return(void *arg) {
    struct thread_info *info = arg;
    info->seen_pid = getpid();
    info->seen_tid = pthread_self();
    yield();
    return (void *)(uintptr_t)(info->value * 10);
}

static void *worker_exit(void *arg) {
    int v = (int)(uintptr_t)arg;
    pthread_exit((void *)(uintptr_t)(v + 5));
}

static int pthreads_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    pid_t my_pid = getpid();
    pthread_t my_tid = pthread_self();

    /* Error checks. */
    pthread_t dummy = 0;
    if (pthread_create(&dummy, (const void *)1, worker_return, NULL) != -EINVAL) {
        return 1;
    }
    if (pthread_join(my_tid, NULL) != -EDEADLK) {
        return 2;
    }
    if (pthread_join(9999, NULL) != -ESRCH) {
        return 3;
    }

    /* Create two threads: one returns, one calls pthread_exit. */
    struct thread_info info = {0, 0, 7};
    pthread_t t1 = 0, t2 = 0;
    if (pthread_create(&t1, NULL, worker_return, &info) != 0) {
        return 4;
    }
    if (pthread_create(&t2, NULL, worker_exit, (void *)100) != 0) {
        return 5;
    }

    void *r1 = NULL, *r2 = NULL;
    if (pthread_join(t1, &r1) != 0 || (uintptr_t)r1 != 70u) {
        return 6;
    }
    if (info.seen_pid != my_pid || info.seen_tid != t1 || t1 == my_tid) {
        return 7;
    }
    if (pthread_join(t2, &r2) != 0 || (uintptr_t)r2 != 105u) {
        return 8;
    }
    /* Duplicate join fails. */
    if (pthread_join(t1, NULL) != -ESRCH) {
        return 9;
    }

    /* Up to PTHREADS_PER_PROC_MAX (4) threads total (main + 3 workers). */
    pthread_t pool[3];
    for (int i = 0; i < 3; ++i) {
        if (pthread_create(&pool[i], NULL, worker_exit, (void *)(uintptr_t)i) != 0) {
            return 10 + i;
        }
    }
    if (pthread_create(&dummy, NULL, worker_exit, NULL) != -EAGAIN) {
        return 14;
    }
    for (int i = 0; i < 3; ++i) {
        void *rv = NULL;
        if (pthread_join(pool[i], &rv) != 0 || (uintptr_t)rv != (uintptr_t)(i + 5)) {
            return 20 + i;
        }
    }

    /* Slots are reusable after joining. */
    if (pthread_create(&t1, NULL, worker_exit, (void *)50) != 0 ||
        pthread_join(t1, &r1) != 0 || (uintptr_t)r1 != 55u) {
        return 30;
    }

    return 0;
}
PROGRAM(pthreads_prog, pthreads_main);

void selftest(void) {
    pid_t p = spawn("pthreads_prog", NULL);
    int status = -1;
    USER_TEST_REQUIRE(p > 0, 0x1);
    USER_TEST_REQUIRE(waitpid(p, &status, 0) == p && status == 0, 0x2);
    USER_TEST_PASS(0x402);
}
