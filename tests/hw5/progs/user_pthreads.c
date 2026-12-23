/*
 * User module: POSIX-style pthreads running in a real user address space.
 * Verifies distinct per-thread user stacks, shared process globals synchronized
 * via <semaphore.h>, rejection of multi-threaded fork() (-EINVAL), and normal
 * fork() after worker threads are joined.
 */
#include <errno.h>
#include <kernel/program.h>
#include <pthread.h>
#include <semaphore.h>
#include <spawn.h>
#include <stdint.h>
#include <sys/wait.h>
#include <unistd.h>

static sem_t lock;
static sem_t ready;
static sem_t release;
static int shared_sum = 0;
static uintptr_t worker_sp[2];

static void *adder_worker(void *arg) {
    int id = (int)(uintptr_t)arg;
    volatile int local = id + 100;
    worker_sp[id] = (uintptr_t)&local;

    if (id == 0) {
        sem_post(&ready);
        sem_wait(&release);
    }

    for (int i = 0; i < 10; ++i) {
        sem_wait(&lock);
        shared_sum += (id + 1);
        sem_post(&lock);
        yield();
    }

    if (id == 1) {
        pthread_exit((void *)(uintptr_t)(local + 1));
    }
    return (void *)(uintptr_t)(local + 2);
}

static int user_pthreads_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    volatile int main_local = 0;
    uintptr_t main_sp = (uintptr_t)&main_local;

    if (sem_init(&lock, 0, 1) != 0 ||
        sem_init(&ready, 0, 0) != 0 ||
        sem_init(&release, 0, 0) != 0) {
        return 1;
    }

    pthread_t t0 = 0, t1 = 0;
    if (pthread_create(&t0, NULL, adder_worker, (void *)0) != 0) {
        return 2;
    }
    if (pthread_create(&t1, NULL, adder_worker, (void *)1) != 0) {
        return 3;
    }

    /* Wait until worker 0 is running, then verify multi-threaded fork() fails. */
    sem_wait(&ready);
    if (fork() != -EINVAL) {
        return 4;
    }
    sem_post(&release);

    void *r0 = NULL, *r1 = NULL;
    if (pthread_join(t0, &r0) != 0 || (uintptr_t)r0 != 102u) {
        return 5;
    }
    if (pthread_join(t1, &r1) != 0 || (uintptr_t)r1 != 102u) {
        return 6;
    }

    /* Expected shared_sum = 10*1 + 10*2 = 30. */
    if (shared_sum != 30) {
        return 7;
    }

    /* All three threads must have distinct, well-separated user stacks. */
    if (worker_sp[0] == 0 || worker_sp[1] == 0 ||
        worker_sp[0] == worker_sp[1] ||
        worker_sp[0] == main_sp || worker_sp[1] == main_sp) {
        return 8;
    }
    uintptr_t d01 = worker_sp[0] > worker_sp[1] ? worker_sp[0] - worker_sp[1]
                                                : worker_sp[1] - worker_sp[0];
    if (d01 < 4096u) {
        return 9;
    }

    /* Once back to single-threaded, fork() succeeds. */
    pid_t child = fork();
    if (child < 0) {
        return 10;
    }
    if (child == 0) {
        return 11;
    }
    int st = -1;
    if (waitpid(child, &st, 0) != child ||
        !WIFEXITED(st) || WEXITSTATUS(st) != 11) {
        return 12;
    }

    sem_destroy(&lock);
    sem_destroy(&ready);
    sem_destroy(&release);
    return 0;
}

PROGRAM(user_pthreads, user_pthreads_main);
