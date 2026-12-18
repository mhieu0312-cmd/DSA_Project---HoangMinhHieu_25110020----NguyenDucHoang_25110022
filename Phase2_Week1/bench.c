/* Week 1 benchmark (final round)
   - same pairs for both algorithms (round 1 generated new pairs for each algorithm)
   - 32-bit and 64-bit versions
   - 4 input categories: random, coprime, structured, fibonacci (new)
   - results are kept in `sink` so the compiler cannot remove the calls
   - every measurement is repeated RUNS times, we report median, min, max */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "gcd.h"
#include "inputs.h"

#ifdef _WIN32
#include <windows.h>
static double now_ns(void)
{
    static LARGE_INTEGER freq;
    LARGE_INTEGER t;
    if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t);
    return (double)t.QuadPart * 1e9 / (double)freq.QuadPart;
}
#else
#include <time.h>
static double now_ns(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1e9 + t.tv_nsec;
}
#endif

#define NPAIRS 1000
#define PASSES 2000   /* 1000 pairs * 2000 passes = 2 million calls per measurement */
#define RUNS 5
#define SEED 20261218ULL

typedef uint32_t (*fn32)(uint32_t, uint32_t);
typedef uint64_t (*fn64)(uint64_t, uint64_t);

volatile uint64_t sink;

static uint64_t A[NPAIRS], B[NPAIRS];

static double time32(fn32 f)
{
    uint64_t s = 0;
    double t0 = now_ns();
    for (int p = 0; p < PASSES; p++)
        for (int i = 0; i < NPAIRS; i++)
            s += f((uint32_t)A[i], (uint32_t)B[i]);
    double t1 = now_ns();
    sink += s;
    return (t1 - t0) / ((double)PASSES * NPAIRS);
}

static double time64(fn64 f)
{
    uint64_t s = 0;
    double t0 = now_ns();
    for (int p = 0; p < PASSES; p++)
        for (int i = 0; i < NPAIRS; i++)
            s += f(A[i], B[i]);
    double t1 = now_ns();
    sink += s;
    return (t1 - t0) / ((double)PASSES * NPAIRS);
}

static int cmp_double(const void *x, const void *y)
{
    double a = *(const double *)x, b = *(const double *)y;
    return (a > b) - (a < b);
}

int main(void)
{
    const char *algo[2] = { "euclid", "binary" };
    FILE *csv = fopen("week1_bench.csv", "w");
    if (!csv) {
        printf("cannot open week1_bench.csv\n");
        return 1;
    }
    fprintf(csv, "bits,category,algorithm,run,ns_per_call\n");

#ifdef __VERSION__
    printf("compiler: gcc %s\n", __VERSION__);
#endif
    printf("pairs per category: %d, calls per measurement: %d, runs: %d, seed: %llu\n\n",
           NPAIRS, NPAIRS * PASSES, RUNS, SEED);
    printf("%-5s %-11s %-7s %10s %10s %10s\n", "bits", "category", "algo", "median", "min", "max");

    for (int bits = 32; bits <= 64; bits += 32) {
        for (int cat = 0; cat < NUM_CATS; cat++) {
            rng_seed(SEED + cat);
            make_pairs(cat, bits, NPAIRS, A, B);

            /* check: both algorithms must give the same answer before we time them */
            for (int i = 0; i < NPAIRS; i++) {
                uint64_t g1 = bits == 32 ? euclid32((uint32_t)A[i], (uint32_t)B[i]) : euclid64(A[i], B[i]);
                uint64_t g2 = bits == 32 ? binary32((uint32_t)A[i], (uint32_t)B[i]) : binary64(A[i], B[i]);
                if (g1 != g2) {
                    printf("MISMATCH gcd(%llu, %llu): euclid=%llu binary=%llu\n",
                           (unsigned long long)A[i], (unsigned long long)B[i],
                           (unsigned long long)g1, (unsigned long long)g2);
                    return 1;
                }
            }

            double t[2][RUNS];
            for (int r = 0; r < RUNS; r++) {
                if (bits == 32) {
                    t[0][r] = time32(euclid32);
                    t[1][r] = time32(binary32);
                } else {
                    t[0][r] = time64(euclid64);
                    t[1][r] = time64(binary64);
                }
                for (int k = 0; k < 2; k++)
                    fprintf(csv, "%d,%s,%s,%d,%.3f\n", bits, CAT_NAMES[cat], algo[k], r + 1, t[k][r]);
            }

            for (int k = 0; k < 2; k++) {
                qsort(t[k], RUNS, sizeof(double), cmp_double);
                printf("%-5d %-11s %-7s %8.2fns %8.2fns %8.2fns\n",
                       bits, CAT_NAMES[cat], algo[k], t[k][RUNS / 2], t[k][0], t[k][RUNS - 1]);
            }
        }
        printf("\n");
    }

    fclose(csv);
    printf("(sink = %llu)\nraw data: week1_bench.csv\n", (unsigned long long)sink);
    return 0;
}
