/* So sanh 5 cach tinh GCD tren so 32-bit va 64-bit:
   - euclid     : phep chia (Phase2_Week1/gcd.c)
   - naive      : binary GCD dich tung bit (Phase2_Week1/gcd.c)
   - ctz        : binary GCD, bo het bit 0 cuoi bang 1 lenh ctz
   - branchless : nhu ctz nhung khong re nhanh khi so sanh a, b
   - stein_ctz  : ban Hieu viet, 64-bit (so 32-bit thi doi sang 64-bit roi goi)
   ctz viet theo y tuong cua Lemire va Corderoy (gcdwikipedia2fast):
   https://lemire.me/blog/2013/12/26/fastest-way-to-compute-the-greatest-common-divisor/

   Dung chung bo so voi tuan 1 (inputs.c, seed 20261218).
   build: gcc -std=c11 -O3 -o gcd_ctz_bench gcd_ctz_bench.c ../Phase2_Week1/gcd.c ../Phase2_Week1/inputs.c
   chay : ./gcd_ctz_bench [ten_file.csv]     (mac dinh gcd_ctz_bench.csv)
          ./gcd_ctz_bench --check            (chi kiem tra dung sai, khong do)
          ./gcd_ctz_bench --repeat [file]    (thu cap so lap lai, mac dinh gcd_repeat_pairs.csv) */

#include "timer_portable.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../Phase2_Week1/gcd.h"
#include "../Phase2_Week1/inputs.h"

#define NPAIRS 1000
#define PASSES 200    /* 200.000 lan goi cho moi phep do */
#define RUNS   9
#define SEED   20261218ULL
#define NALGO  5

static uint32_t ctz32(uint32_t a, uint32_t b)
{
    if (a == 0) return b;
    if (b == 0) return a;
    int k = __builtin_ctz(a | b);
    a >>= __builtin_ctz(a);
    while (b != 0) {
        b >>= __builtin_ctz(b);
        if (a > b) { uint32_t t = a; a = b; b = t; }
        b -= a;
    }
    return a << k;
}

static uint64_t ctz64(uint64_t a, uint64_t b)
{
    if (a == 0) return b;
    if (b == 0) return a;
    int k = __builtin_ctzll(a | b);
    a >>= __builtin_ctzll(a);
    while (b != 0) {
        b >>= __builtin_ctzll(b);
        if (a > b) { uint64_t t = a; a = b; b = t; }
        b -= a;
    }
    return a << k;
}

/* mask = toan bit 1 neu b < a, nguoc lai = 0. Khi do:
   a + (d & mask) = min(a, b)   va   (d ^ mask) - mask = |b - a| */
static uint32_t branchless32(uint32_t a, uint32_t b)
{
    if (a == 0) return b;
    if (b == 0) return a;
    int k = __builtin_ctz(a | b);
    a >>= __builtin_ctz(a);
    b >>= __builtin_ctz(b);
    while (a != b) {
        uint32_t d = b - a;
        uint32_t mask = 0u - (uint32_t)(b < a);
        a += d & mask;
        b = ((d ^ mask) - mask) >> __builtin_ctz(d);
    }
    return a << k;
}

static uint64_t branchless64(uint64_t a, uint64_t b)
{
    if (a == 0) return b;
    if (b == 0) return a;
    int k = __builtin_ctzll(a | b);
    a >>= __builtin_ctzll(a);
    b >>= __builtin_ctzll(b);
    while (a != b) {
        uint64_t d = b - a;
        uint64_t mask = 0ull - (uint64_t)(b < a);
        a += d & mask;
        b = ((d ^ mask) - mask) >> __builtin_ctzll(d);
    }
    return a << k;
}

/* ---- ban cua Hieu ---- */
static inline int ctz_u64(uint64_t x) {
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_ctzll(x);
#else
    int c = 0;
    while ((x & 1ULL) == 0ULL) {
        x >>= 1;
        c++;
    }
    return c;
#endif
}

static uint64_t gcd_stein_ctz(uint64_t a, uint64_t b) {
    if (a == 0) return b;
    if (b == 0) return a;

    int sa = ctz_u64(a);
    int sb = ctz_u64(b);
    int shift = sa < sb ? sa : sb;
    a >>= sa;
    b >>= sb;

    while (b != 0) {
        b >>= ctz_u64(b);
        if (a > b) {
            uint64_t t = a;
            a = b;
            b = t;
        }
        b -= a;
    }
    return a << shift;
}

static uint32_t stein32(uint32_t a, uint32_t b) { return (uint32_t)gcd_stein_ctz(a, b); }

typedef uint32_t (*fn32)(uint32_t, uint32_t);
typedef uint64_t (*fn64)(uint64_t, uint64_t);

static const char *NAMES[NALGO] = { "euclid", "naive", "ctz", "branchless", "stein_ctz" };
static const fn32 F32[NALGO] = { euclid32, binary32, ctz32, branchless32, stein32 };
static const fn64 F64[NALGO] = { euclid64, binary64, ctz64, branchless64, gcd_stein_ctz };

static uint64_t A[NPAIRS], B[NPAIRS];
static uint32_t A32[NPAIRS], B32[NPAIRS];
static volatile uint64_t sink;

/* cac ham phai cho cung ket qua, tra ve so cap bi sai */
static int check_pair(uint64_t a, uint64_t b)
{
    int bad = 0;
    for (int k = 1; k < NALGO; k++) {
        if (F64[k](a, b) != euclid64(a, b)) bad = 1;
        if (F32[k]((uint32_t)a, (uint32_t)b) != euclid32((uint32_t)a, (uint32_t)b)) bad = 1;
    }
    if (bad) printf("SAI: gcd(%llu, %llu)\n", (unsigned long long)a, (unsigned long long)b);
    return bad;
}

static int check_all(void)
{
    const uint64_t edge[] = { 0, 1, 2, 3, 6, 48, 18, 1ull << 31, 1ull << 32, 1ull << 63,
                              UINT32_MAX, UINT64_MAX, UINT64_MAX - 1, fib(46), fib(47), fib(92), fib(93) };
    int n = (int)(sizeof edge / sizeof edge[0]), bad = 0, total = 0;
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++, total++)
            bad += check_pair(edge[i], edge[j]);
    rng_seed(1);
    for (int i = 0; i < 200000; i++, total++) {
        uint64_t a = rng_next() >> (rng_next() % 64);
        uint64_t b = rng_next() >> (rng_next() % 64);
        bad += check_pair(a, b);
    }
    printf("kiem tra %d cap, %d ham, 32-bit va 64-bit: %s (%d sai)\n\n", total, NALGO, bad ? "FAIL" : "PASS", bad);
    return bad;
}

static double time_one(int bits, int k)
{
    uint64_t s = 0;
    double t0 = timer_now_ns();
    for (int p = 0; p < PASSES; p++) {
        if (bits == 32)
            for (int i = 0; i < NPAIRS; i++) s += F32[k](A32[i], B32[i]);
        else
            for (int i = 0; i < NPAIRS; i++) s += F64[k](A[i], B[i]);
    }
    double t1 = timer_now_ns();
    sink += s;
    return (t1 - t0) / ((double)PASSES * NPAIRS);
}

static int cmp_double(const void *x, const void *y)
{
    double a = *(const double *)x, b = *(const double *)y;
    return (a > b) - (a < b);
}

/* Nhom fibonacci chi co vai cap khac nhau, lap lai nhieu lan. Phep thu nay xem viec lap
   lai do co lam ket qua nhanh hon khong: van la so random 64-bit, moi luot van 1000 lan goi,
   nhung chi dung 1000, 100 hoac 10 cap khac nhau. Do tren nhieu nhom roi lay trung binh. */
static int run_repeat(const char *path)
{
    static uint64_t a0[NPAIRS], b0[NPAIRS];
    const int sizes[] = { 1000, 100, 10 };
    FILE *csv = fopen(path, "w");
    if (!csv) {
        printf("khong mo duoc file %s\n", path);
        return 1;
    }
    fprintf(csv, "distinct_pairs,algorithm,mean_ns\n");
    rng_seed(SEED);
    make_pairs(CAT_RANDOM, 64, NPAIRS, a0, b0);

    for (int s = 0; s < 3; s++) {
        int size = sizes[s], groups = NPAIRS / size;
        double sum[NALGO] = { 0 };
        if (groups > 20) groups = 20;
        for (int g = 0; g < groups; g++) {
            for (int i = 0; i < NPAIRS; i++) {
                A[i] = a0[g * size + i % size];
                B[i] = b0[g * size + i % size];
            }
            for (int k = 0; k < NALGO; k++) {
                double t[RUNS];
                for (int r = 0; r < RUNS; r++) t[r] = time_one(64, k);
                qsort(t, RUNS, sizeof(double), cmp_double);
                sum[k] += t[RUNS / 2];
            }
        }
        printf("%4d cap khac nhau:", size);
        for (int k = 0; k < NALGO; k++) {
            printf("  %s %.1f", NAMES[k], sum[k] / groups);
            fprintf(csv, "%d,%s,%.3f\n", size, NAMES[k], sum[k] / groups);
        }
        printf("\n");
    }
    fclose(csv);
    printf("da ghi %s\n", path);
    return 0;
}

int main(int argc, char **argv)
{
    if (check_all() != 0) return 1;
    if (argc > 1 && strcmp(argv[1], "--check") == 0) return 0;
    if (argc > 1 && strcmp(argv[1], "--repeat") == 0)
        return run_repeat(argc > 2 ? argv[2] : "gcd_repeat_pairs.csv");

    const char *path = argc > 1 ? argv[1] : "gcd_ctz_bench.csv";
    FILE *csv = fopen(path, "w");
    if (!csv) {
        printf("khong mo duoc file %s\n", path);
        return 1;
    }
    fprintf(csv, "bits,category,algorithm,median_ns,min_ns,max_ns,speedup_vs_euclid\n");
    printf("%s %s, compiler %s\n", timer_os_name(), timer_arch_name(), __VERSION__);
    printf("%d cap moi loai, %d lan goi moi phep do, do %d lan lay median\n\n", NPAIRS, NPAIRS * PASSES, RUNS);
    printf("%-5s %-11s %-11s %9s %9s %9s %10s\n", "bits", "input", "ham", "median", "min", "max", "vs euclid");

    for (int bits = 32; bits <= 64; bits += 32) {
        for (int cat = 0; cat < NUM_CATS; cat++) {
            rng_seed(SEED + cat);
            make_pairs(cat, bits, NPAIRS, A, B);
            for (int i = 0; i < NPAIRS; i++) {
                A32[i] = (uint32_t)A[i];
                B32[i] = (uint32_t)B[i];
            }

            /* do xen ke cac ham trong moi luot, de neu may cham di thi ham nao cung bi */
            double t[NALGO][RUNS];
            for (int r = 0; r < RUNS; r++)
                for (int k = 0; k < NALGO; k++)
                    t[k][r] = time_one(bits, k);

            for (int k = 0; k < NALGO; k++)
                qsort(t[k], RUNS, sizeof(double), cmp_double);
            for (int k = 0; k < NALGO; k++) {
                double med = t[k][RUNS / 2], speedup = t[0][RUNS / 2] / med;
                printf("%-5d %-11s %-11s %9.2f %9.2f %9.2f %9.2fx\n",
                       bits, CAT_NAMES[cat], NAMES[k], med, t[k][0], t[k][RUNS - 1], speedup);
                fprintf(csv, "%d,%s,%s,%.3f,%.3f,%.3f,%.3f\n",
                        bits, CAT_NAMES[cat], NAMES[k], med, t[k][0], t[k][RUNS - 1], speedup);
            }
        }
        printf("\n");
    }
    fclose(csv);
    printf("da ghi %s\n", path);
    return 0;
}
