/* Portable C11 orthogonal calibration micro-kernels for PACE SKU characterization.
 * Compiles without platform-specific inline assembly across x86_64, ARM64, Linux, macOS, and Windows.
 */
#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(_WIN32)
#include <windows.h>
#endif

static volatile double g_fp_sink = 0.0;
static volatile uint64_t g_u64_sink = 0ULL;

static uint64_t monotonic_or_utc_ns(void) {
#if defined(_WIN32)
    LARGE_INTEGER freq, counter;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&counter);
    return (uint64_t)(((long double)counter.QuadPart * 1000000000.0L) / (long double)freq.QuadPart);
#else
    struct timespec ts;
#if defined(CLOCK_MONOTONIC)
    if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0) {
        return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
    }
#endif
    timespec_get(&ts, TIME_UTC);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
#endif
}

static uint64_t run_idle(uint64_t duration_us) {
#if defined(_WIN32)
    DWORD ms = (DWORD)((duration_us + 999ULL) / 1000ULL);
    if (ms == 0) ms = 1;
    Sleep(ms);
#else
    struct timespec req;
    req.tv_sec = (time_t)(duration_us / 1000000ULL);
    req.tv_nsec = (long)((duration_us % 1000000ULL) * 1000ULL);
    while (nanosleep(&req, &req) != 0) {
    }
#endif
    g_u64_sink = duration_us;
    return duration_us;
}

static uint64_t run_alu_reg(uint64_t iterations) {
    double a0 = 1.000001, a1 = 1.000002, a2 = 1.000003, a3 = 1.000004;
    double a4 = 1.000005, a5 = 1.000006, a6 = 1.000007, a7 = 1.000008;
    const double mul = 0.99999997;
    const double add = 1.00000003e-6;
    for (uint64_t i = 0; i < iterations; ++i) {
        a0 = a0 * mul + add;
        a1 = a1 * mul + add;
        a2 = a2 * mul + add;
        a3 = a3 * mul + add;
        a4 = a4 * mul + add;
        a5 = a5 * mul + add;
        a6 = a6 * mul + add;
        a7 = a7 * mul + add;
    }
    double tot = (a0 + a1) + (a2 + a3) + (a4 + a5) + (a6 + a7);
    g_fp_sink = tot;
    return (uint64_t)(tot * 1e6);
}

static uint64_t run_cache_chase(size_t bytes, uint64_t iterations) {
    size_t count = bytes / sizeof(uint64_t);
    if (count < 64) count = 64;
    uint64_t *ring = (uint64_t *)malloc(count * sizeof(uint64_t));
    if (!ring) return 0;

    /* Strided single-cycle permutation across cache lines (step = 8 uint64_t = 64 B + 1 coprime offset). */
    size_t lines = count / 8;
    if (lines < 4) lines = 4;
    size_t usable = lines * 8;
    for (size_t i = 0; i < usable; ++i) {
        size_t next_line = ((i / 8) + 7) % lines;
        size_t next_word = ((i % 8) + ((next_line == 0) ? 1 : 0)) % 8;
        ring[i] = (uint64_t)(next_line * 8 + next_word);
    }

    uint64_t idx = 0;
    uint64_t acc = 0;
    for (uint64_t i = 0; i < iterations; ++i) {
        idx = ring[idx];
        acc += idx;
    }
    g_u64_sink = acc;
    free(ring);
    return acc;
}

static uint64_t run_dram_stream(uint64_t iterations) {
    const size_t count = (32ULL * 1024ULL * 1024ULL) / sizeof(uint64_t); /* 32 MiB */
    uint64_t *buf = (uint64_t *)malloc(count * sizeof(uint64_t));
    if (!buf) return 0;
    for (size_t i = 0; i < count; i += 8) {
        buf[i] = (uint64_t)i * 6364136223846793005ULL + 1ULL;
    }
    uint64_t acc = 0;
    size_t idx = 0;
    for (uint64_t i = 0; i < iterations; ++i) {
        uint64_t v = buf[idx];
        acc ^= v;
        buf[idx] = v + 1ULL;
        idx += 8; /* 64-byte cache-line stride */
        if (idx >= count) idx = 0;
    }
    g_u64_sink = acc;
    free(buf);
    return acc;
}

static uint64_t run_branch_miss(uint64_t iterations) {
    uint64_t table[1024];
    for (size_t i = 0; i < 1024; ++i) {
        table[i] = (uint64_t)(i * 2654435761ULL + 17ULL);
    }
    uint64_t lfsr = 0xACE1CAFEBABE1234ULL;
    uint64_t acc = 0;
    for (uint64_t i = 0; i < iterations; ++i) {
        uint64_t lsb = lfsr & 1ULL;
        lfsr >>= 1;
        if (lsb) {
            lfsr ^= 0xD800000000000000ULL;
        }
        /* Data-dependent memory read vs store prevents trivial cmov if-conversion. */
        if (((lfsr >> 11) ^ (lfsr >> 37)) & 1ULL) {
            acc += table[lfsr & 1023ULL];
        } else {
            table[(lfsr >> 10) & 1023ULL] ^= (acc + i);
            acc ^= lfsr;
        }
    }
    g_u64_sink = acc ^ table[acc & 1023ULL];
    return g_u64_sink;
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "usage: %s <idle|alu_reg|l1_hit|l2_hit|llc_hit|dram_stream|branch_miss> <iterations>\n", argv[0]);
        return 2;
    }
    const char *kernel = argv[1];
    char *end = NULL;
    uint64_t iterations = (uint64_t)strtoull(argv[2], &end, 10);
    if (!end || *end != '\0' || iterations == 0) {
        fprintf(stderr, "invalid positive iteration count: %s\n", argv[2]);
        return 2;
    }

    uint64_t checksum = 0;
    uint64_t t0 = monotonic_or_utc_ns();
    if (strcmp(kernel, "idle") == 0) {
        checksum = run_idle(iterations);
    } else if (strcmp(kernel, "alu_reg") == 0) {
        checksum = run_alu_reg(iterations);
    } else if (strcmp(kernel, "l1_hit") == 0) {
        checksum = run_cache_chase(16ULL * 1024ULL, iterations);
    } else if (strcmp(kernel, "l2_hit") == 0) {
        checksum = run_cache_chase(192ULL * 1024ULL, iterations);
    } else if (strcmp(kernel, "llc_hit") == 0) {
        checksum = run_cache_chase(4ULL * 1024ULL * 1024ULL, iterations);
    } else if (strcmp(kernel, "dram_stream") == 0) {
        checksum = run_dram_stream(iterations);
    } else if (strcmp(kernel, "branch_miss") == 0) {
        checksum = run_branch_miss(iterations);
    } else {
        fprintf(stderr, "unknown kernel: %s\n", kernel);
        return 2;
    }
    uint64_t t1 = monotonic_or_utc_ns();
    uint64_t elapsed_ns = (t1 >= t0) ? (t1 - t0) : 0ULL;

    printf("{\"kernel\":\"%s\",\"iterations\":%llu,\"elapsed_ns\":%llu,\"checksum\":%llu}\n",
           kernel,
           (unsigned long long)iterations,
           (unsigned long long)elapsed_ns,
           (unsigned long long)checksum);
    return 0;
}
