/* Portable high-resolution cycle and nanosecond timer (C11)
   - x86_64 (Windows MinGW GCC & Linux GCC): serialized RDTSC via _mm_lfence() + __rdtsc()
   - Non-x86_64 fallback: QueryPerformanceCounter on Windows, clock_gettime(CLOCK_MONOTONIC) on Linux/POSIX
   - Wall-clock nanoseconds: QPC on Windows, clock_gettime(CLOCK_MONOTONIC) on Linux/POSIX
   - Zero inline assembly; compiles cleanly with -std=c11 -O3 -Wall -Wextra
*/

#ifndef TIMER_PORTABLE_H
#define TIMER_PORTABLE_H

#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdint.h>
#include <stdatomic.h>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <time.h>
#endif

#if defined(__x86_64__) || defined(_M_X64)
#define TIMER_HAS_RDTSC 1
#if defined(_MSC_VER)
#include <intrin.h>
#else
#include <x86intrin.h>
#endif
#else
#define TIMER_HAS_RDTSC 0
#endif

/* Compiler memory barrier (portable C11, no inline assembly) */
static inline void timer_compiler_barrier(void)
{
    atomic_signal_fence(memory_order_seq_cst);
}

/* Monotonic wall-clock time in nanoseconds */
static inline double timer_now_ns(void)
{
#if defined(_WIN32)
    static LARGE_INTEGER freq = { { 0, 0 } };
    LARGE_INTEGER counter;
    if (freq.QuadPart == 0) {
        QueryPerformanceFrequency(&freq);
    }
    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart * 1e9 / (double)freq.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e9 + (double)ts.tv_nsec;
#endif
}

/* Serialized CPU cycle counter (x86_64 RDTSC with LFENCE; portable fallback otherwise) */
static inline uint64_t timer_read_cycles(void)
{
#if TIMER_HAS_RDTSC
    _mm_lfence();
    uint64_t tsc = (uint64_t)__rdtsc();
    _mm_lfence();
    return tsc;
#elif defined(_WIN32)
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    return (uint64_t)counter.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
#endif
}

static inline uint64_t timer_cycles_start(void)
{
    timer_compiler_barrier();
    return timer_read_cycles();
}

static inline uint64_t timer_cycles_end(void)
{
    uint64_t t = timer_read_cycles();
    timer_compiler_barrier();
    return t;
}

static inline const char *timer_os_name(void)
{
#if defined(_WIN32)
    return "Windows";
#elif defined(__linux__)
    return "Linux";
#elif defined(__APPLE__)
    return "macOS";
#else
    return "Unknown-OS";
#endif
}

static inline const char *timer_arch_name(void)
{
#if defined(__x86_64__) || defined(_M_X64)
    return "x86_64";
#elif defined(__aarch64__) || defined(_M_ARM64)
    return "arm64";
#else
    return "other";
#endif
}

static inline const char *timer_cycle_source(void)
{
#if TIMER_HAS_RDTSC
    return "rdtsc+lfence";
#elif defined(_WIN32)
    return "QPC-ticks (fallback)";
#else
    return "clock_gettime-ns (fallback)";
#endif
}

#endif /* TIMER_PORTABLE_H */
