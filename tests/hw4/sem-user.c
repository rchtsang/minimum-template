/*
 * Program-API test: user semaphores (<semaphore.h>) synchronizing pthreads.
 * Verifies pshared != 0 error, binary-semaphore mutual exclusion, and
 * producer-consumer signaling between sibling pthreads.
 */
#include <errno.h>
#include <kernel/program.h>
#include <kernel/selftest.h>
#include <pthread.h>
#include <semaphore.h>
#include <spawn.h>
#include <sys/wait.h>
#include <test.h>

static sem_t lock_sem;
static sem_t ready_sem;
static volatile int total;
static volatile int handoff_val;

static void *adder(void *arg) {
    (void)arg;
    for (int i = 0; i < 30; ++i) {
        sem_wait(&lock_sem);
        int v = total;
        yield();
        total = v + 1;
        sem_post(&lock_sem);
    }
    return NULL;
}

static void *signaler(void *arg) {
    (void)arg;
    sleep_ticks(3);
    handoff_val = 1234;
    sem_post(&ready_sem);
    return NULL;
}

static int sem_prog_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    sem_t bad;
    if (sem_init(&bad, 1, 0) != -EINVAL) {
        return 1;
    }
    if (sem_init(&lock_sem, 0, 1) != 0 || sem_init(&ready_sem, 0, 0) != 0) {
        return 2;
    }

    /* Binary semaphore mutual exclusion across 2 pthreads. */
    total = 0;
    pthread_t a, b;
    if (pthread_create(&a, NULL, adder, NULL) != 0 ||
        pthread_create(&b, NULL, adder, NULL) != 0) {
        return 3;
    }
    if (pthread_join(a, NULL) != 0 || pthread_join(b, NULL) != 0) {
        return 4;
    }
    if (total != 60) {
        return 5;
    }

    /* Blocking handoff via semaphore initialized to 0. */
    handoff_val = 0;
    pthread_t s;
    if (pthread_create(&s, NULL, signaler, NULL) != 0) {
        return 6;
    }
    if (sem_wait(&ready_sem) != 0 || handoff_val != 1234) {
        return 7;
    }
    if (pthread_join(s, NULL) != 0) {
        return 8;
    }

    if (sem_destroy(&lock_sem) != 0 || sem_destroy(&ready_sem) != 0) {
        return 9;
    }
    if (sem_wait(&lock_sem) != -EINVAL) {
        return 10;
    }
    return 0;
}
PROGRAM(sem_prog, sem_prog_main);

void selftest(void) {
    pid_t p = spawn("sem_prog", NULL);
    int status = -1;
    USER_TEST_REQUIRE(p > 0, 0x1);
    USER_TEST_REQUIRE(waitpid(p, &status, 0) == p && status == 0, 0x2);
    USER_TEST_PASS(0x403);
}
