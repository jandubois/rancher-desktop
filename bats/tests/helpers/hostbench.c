// SPDX-License-Identifier: Apache-2.0
// SPDX-FileCopyrightText: SUSE LLC
// SPDX-FileCopyrightText: The Rancher Desktop Authors

// Scratch code for a CI experiment; not for merging.
//
// Time the kinds of work that a hypervisor can slow down, and print the median
// of five rounds of each on one line.  Runs on the macOS host and, built as
// guestbench, inside the Linux guest.

#define _GNU_SOURCE
#include <pthread.h>
#include <spawn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define ROUNDS 5
#define PAGE 4096
#define MB (1024UL * 1024UL)

extern char **environ;

static double now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1e9 + ts.tv_nsec;
}

static void check(int ok, const char *what) {
    if (!ok) {
        perror(what);
        exit(1);
    }
}

static double bench_syscall(void) {
    const int n = 500000;
    double start = now_ns();
    for (int i = 0; i < n; i++) {
        getppid();
    }
    return (now_ns() - start) / n;
}

// The cpuid instruction always exits to the hypervisor.
static double bench_cpuid(void) {
#if defined(__x86_64__)
    const int n = 50000;
    double start = now_ns();
    for (int i = 0; i < n; i++) {
        uint32_t a = 0, b, c = 0, d;
        __asm__ volatile("cpuid" : "+a"(a), "=b"(b), "+c"(c), "=d"(d));
    }
    return (now_ns() - start) / n;
#else
    return 0;
#endif
}

static double bench_fault(void) {
    const size_t size = 256 * MB;
    double start = now_ns();
    char *p = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0);
    check(p != MAP_FAILED, "mmap");
    for (size_t i = 0; i < size; i += PAGE) {
        p[i] = 1;
    }
    munmap(p, size);
    return (now_ns() - start) / (size / PAGE);
}

static double bench_spawn(void) {
    const int n = 40;
#if defined(__APPLE__)
    char *argv[] = {"/usr/bin/true", NULL};
#else
    char *argv[] = {"/bin/true", NULL};
#endif
    double start = now_ns();
    for (int i = 0; i < n; i++) {
        pid_t pid;
        int status;
        check(posix_spawn(&pid, argv[0], NULL, NULL, argv, environ) == 0, "posix_spawn");
        check(waitpid(pid, &status, 0) == pid && status == 0, "waitpid");
    }
    return (now_ns() - start) / n;
}

static int ping[2], pong[2];

static void *echo(void *arg) {
    char c;
    for (int i = 0; i < *(int *)arg; i++) {
        check(read(ping[0], &c, 1) == 1, "read ping");
        check(write(pong[1], &c, 1) == 1, "write pong");
    }
    return NULL;
}

static double bench_pingpong(void) {
    int n = 10000;
    char c = 0;
    pthread_t thread;
    check(pthread_create(&thread, NULL, echo, &n) == 0, "pthread_create");
    double start = now_ns();
    for (int i = 0; i < n; i++) {
        check(write(ping[1], &c, 1) == 1, "write ping");
        check(read(pong[0], &c, 1) == 1, "read pong");
    }
    double elapsed = now_ns() - start;
    pthread_join(thread, NULL);
    return elapsed / n;
}

// How much longer than requested a 1 ms sleep takes.
static double bench_sleep(void) {
    const int n = 200;
    double start = now_ns();
    for (int i = 0; i < n; i++) {
        usleep(1000);
    }
    return (now_ns() - start) / n - 1e6;
}

// Follow a random cycle through 512 MB, one cache line per page, so that
// nearly every step misses the TLB.
static double bench_chase(void) {
    static uint32_t *buffer;
    static size_t at;
    const size_t pages = 512 * MB / PAGE;
    const size_t stride = PAGE / sizeof(uint32_t);
    if (!buffer) {
        buffer = mmap(NULL, pages * PAGE, PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0);
        check(buffer != MAP_FAILED, "mmap");
        for (size_t i = 0; i < pages; i++) {
            buffer[i * stride] = (uint32_t)i;
        }
        for (size_t i = pages - 1; i > 0; i--) {
            size_t j = (size_t)random() % i;
            uint32_t tmp = buffer[i * stride];
            buffer[i * stride] = buffer[j * stride];
            buffer[j * stride] = tmp;
        }
    }
    const int n = 1000000;
    double start = now_ns();
    for (int i = 0; i < n; i++) {
        at = buffer[at * stride];
    }
    double elapsed = now_ns() - start;
    check(at < pages, "chase");
    return elapsed / n;
}

// Nanoseconds that one spinning thread lost in gaps of more than 20 us.
static void *spin(void *arg) {
    double start = now_ns(), last = start, lost = 0;
    while (last - start < 1e9) {
        double t = now_ns();
        if (t - last > 20000) {
            lost += t - last;
        }
        last = t;
    }
    *(double *)arg = lost;
    return NULL;
}

// Percentage of one second that a spinning thread per CPU did not get to run.
static double bench_lost(void) {
    enum { MAX = 16 };
    long cpus = sysconf(_SC_NPROCESSORS_ONLN);
    if (cpus > MAX) {
        cpus = MAX;
    }
    pthread_t threads[MAX];
    double lost[MAX], total = 0;
    for (long i = 0; i < cpus; i++) {
        check(pthread_create(&threads[i], NULL, spin, &lost[i]) == 0, "pthread_create");
    }
    for (long i = 0; i < cpus; i++) {
        pthread_join(threads[i], NULL);
        total += lost[i];
    }
    return total / cpus / 1e7;
}

static int compare(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

int main(void) {
    struct {
        const char *name;
        double (*run)(void);
    } benches[] = {
        {"syscall_ns", bench_syscall}, {"cpuid_ns", bench_cpuid}, {"fault_ns", bench_fault},
        {"spawn_ns", bench_spawn},     {"pingpong_ns", bench_pingpong}, {"sleep_late_ns", bench_sleep},
        {"chase_ns", bench_chase},     {"lost_pct", bench_lost},
    };
    check(pipe(ping) == 0 && pipe(pong) == 0, "pipe");
    for (size_t b = 0; b < sizeof(benches) / sizeof(benches[0]); b++) {
        double result[ROUNDS];
        for (int r = 0; r < ROUNDS; r++) {
            result[r] = benches[b].run();
        }
        qsort(result, ROUNDS, sizeof(double), compare);
        printf("%s%s=%.1f", b ? " " : "", benches[b].name, result[ROUNDS / 2]);
    }
    printf("\n");
    return 0;
}
