/* Phase2_Week3 - Large-Scale Benchmark: Batch GCD vs Pairwise O(N^2)
   Heninger et al. (2012) / Bernstein (2004)
   Compares:
     (a) pairwise_gcd_euclid     (O(N^2) - Week 1 baseline)
     (b) pairwise_gcd_branchless (O(N^2) - Week 2 CTZ/branchless optimization)
     (c) batch_gcd_scan_stats    (O(M(N) log N) - Week 3 Product + Remainder Tree)

   Reuses ../Phase2_Week2/timer_portable.h directly without modifying it.
   Exports results to batch_gcd_bench.csv (binary mode LF '\n' with '#' metadata header).
*/

#include "../Phase2_Week2/timer_portable.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#include "batch_gcd.h"
#include "rsa_dataset.h"
#include "pairwise_gcd.h"

#if defined(__x86_64__) && defined(__GNUC__) && !defined(BENCH_CPU_MODEL)
#include <cpuid.h>
#endif

#ifndef BUILD_FLAGS
#define BUILD_FLAGS "-std=c11 -O3 -Wall -Wextra -D_POSIX_C_SOURCE=200809L"
#endif

#define BENCH_SEED_BASE  20261225ULL
#define BENCH_WEAK_RATIO 0.05
#define MAX_RUNS         5

static void get_cpu_model(char *buf, size_t cap)
{
#ifdef BENCH_CPU_MODEL
    snprintf(buf, cap, "%s", BENCH_CPU_MODEL);
#elif defined(__x86_64__) && defined(__GNUC__)
    unsigned int eax = 0, ebx = 0, ecx = 0, edx = 0;
    if (__get_cpuid(0x80000000U, &eax, &ebx, &ecx, &edx) && eax >= 0x80000004U) {
        unsigned int regs[12];
        __get_cpuid(0x80000002U, &regs[0], &regs[1], &regs[2], &regs[3]);
        __get_cpuid(0x80000003U, &regs[4], &regs[5], &regs[6], &regs[7]);
        __get_cpuid(0x80000004U, &regs[8], &regs[9], &regs[10], &regs[11]);
        char raw[49];
        memcpy(raw, regs, 48U);
        raw[48] = '\0';
        const char *p = raw;
        while (*p == ' ') p++;
        size_t len = strlen(p);
        while (len > 0U && p[len - 1U] == ' ') len--;
        if (len >= cap) len = cap - 1U;
        memcpy(buf, p, len);
        buf[len] = '\0';
        return;
    }
    snprintf(buf, cap, "Unknown x86_64 CPU");
#else
    snprintf(buf, cap, "Unknown CPU");
#endif
}

static void *xmalloc(size_t bytes)
{
    void *p = malloc(bytes ? bytes : 1U);
    if (!p) {
        fprintf(stderr, "batch_gcd_bench: out of memory\n");
        exit(1);
    }
    return p;
}

static int cmp_double(const void *x, const void *y)
{
    double a = *(const double *)x;
    double b = *(const double *)y;
    return (a > b) - (a < b);
}

static double median_of(double *arr, int n)
{
    qsort(arr, (size_t)n, sizeof(double), cmp_double);
    if (n & 1) return arr[n / 2];
    return 0.5 * (arr[n / 2 - 1] + arr[n / 2]);
}

/* Pick the batch_gcd_stats_t run whose total time is the median */
static batch_gcd_stats_t median_batch_stats(const batch_gcd_stats_t *runs, int n)
{
    int idx[MAX_RUNS];
    for (int i = 0; i < n; i++) idx[i] = i;
    /* Simple insertion sort on indices by time_total_ms */
    for (int i = 1; i < n; i++) {
        int key = idx[i];
        int j = i - 1;
        while (j >= 0 && runs[idx[j]].time_total_ms > runs[key].time_total_ms) {
            idx[j + 1] = idx[j];
            j--;
        }
        idx[j + 1] = key;
    }
    return runs[idx[n / 2]];
}

static void warmup_pass(void)
{
    rsa_dataset_t ds;
    if (rsa_dataset_generate(&ds, 256U, BENCH_SEED_BASE, BENCH_WEAK_RATIO) != 0) return;
    uint64_t *f = (uint64_t *)xmalloc(256U * sizeof(uint64_t));
    (void)pairwise_gcd_euclid(ds.moduli, 256U, f);
    (void)pairwise_gcd_branchless(ds.moduli, 256U, f);
    (void)batch_gcd_scan(ds.moduli, 256U, f);
    free(f);
    rsa_dataset_free(&ds);
}

int main(int argc, char **argv)
{
    const char *csv_path = (argc > 1) ? argv[1] : "batch_gcd_bench.csv";

    char cpu_model[128];
    get_cpu_model(cpu_model, sizeof(cpu_model));

    const char *os_name = timer_os_name();
    const char *arch_name = timer_arch_name();
#ifdef __VERSION__
    const char *compiler_str = "gcc " __VERSION__;
#else
    const char *compiler_str = "unknown";
#endif

    printf("=================================================================================================================\n");
    printf("PHASE2_WEEK3 - BATCH GCD vs PAIRWISE O(N^2) BENCHMARK (Heninger et al. 2012)\n");
    printf("=================================================================================================================\n");
    printf("OS / Arch   : %s / %s\n", os_name, arch_name);
    printf("CPU Model   : %s\n", cpu_model);
    printf("Compiler    : %s\n", compiler_str);
    printf("Build Flags : %s\n", BUILD_FLAGS);
    printf("Config      : weak_ratio=%.2f, seed=20261225+N, runs=(5: N<=2048; 3: N=4096..8192; 1: N>=10000)\n",
           BENCH_WEAK_RATIO);
    printf("=================================================================================================================\n\n");
    fflush(stdout);

    /* Light warm-up before measurements */
    warmup_pass();

    FILE *csv = fopen(csv_path, "wb");
    if (!csv) {
        fprintf(stderr, "ERROR: cannot open %s for writing\n", csv_path);
        return 1;
    }

    fprintf(csv, "# benchmark: Phase2_Week3 Batch GCD vs Pairwise O(N^2) (Heninger et al. 2012)\n");
    fprintf(csv, "# os_arch: %s / %s\n", os_name, arch_name);
    fprintf(csv, "# cpu_model: %s\n", cpu_model);
    fprintf(csv, "# compiler: %s\n", compiler_str);
    fprintf(csv, "# build_flags: %s\n", BUILD_FLAGS);
    fprintf(csv, "# config: weak_ratio=%.2f, seed_base=%llu, runs=(5 for N<=2048; 3 for N=4096..8192; 1 for N>=10000)\n",
            BENCH_WEAK_RATIO, (unsigned long long)BENCH_SEED_BASE);
    fprintf(csv,
            "n_keys,seed,n_weak_found,root_bits,tree_levels,"
            "euclid_ms,branchless_ms,batch_total_ms,"
            "batch_product_ms,batch_remainder_ms,batch_leaf_ms,"
            "speedup_vs_euclid,speedup_vs_branchless\n");

    printf("%-6s %5s %8s %4s | %10s %10s | %10s (%8s + %8s + %6s) | %8s %8s\n",
           "N", "weak", "root_bit", "lvl",
           "euclid_ms", "brless_ms",
           "batch_ms", "prod_ms", "rem_ms", "leaf",
           "vs_euc", "vs_brl");
    printf("---------------------------+-----------------------+--------------------------------------------+------------------\n");
    fflush(stdout);

    typedef struct {
        size_t n;
        int    runs;
        int    run_pairwise;
    } BenchCfg;

    const BenchCfg cfgs[] = {
        {   256U, 5, 1 },
        {   512U, 5, 1 },
        {  1024U, 5, 1 },
        {  2048U, 5, 1 },
        {  4096U, 3, 1 },
        {  8192U, 3, 1 },
        { 10000U, 1, 1 },
        { 16384U, 1, 1 },
        { 32768U, 1, 0 }
    };
    const size_t n_cfgs = sizeof(cfgs) / sizeof(cfgs[0]);

    double t_bench_all0 = timer_now_ns();

    for (size_t ci = 0U; ci < n_cfgs; ci++) {
        size_t n = cfgs[ci].n;
        int runs = cfgs[ci].runs;
        int do_pw = cfgs[ci].run_pairwise;
        uint64_t seed = BENCH_SEED_BASE + (uint64_t)n;

        rsa_dataset_t ds;
        if (rsa_dataset_generate(&ds, n, seed, BENCH_WEAK_RATIO) != 0) {
            fprintf(stderr, "ERROR: rsa_dataset_generate failed for N=%llu\n",
                    (unsigned long long)n);
            fclose(csv);
            return 1;
        }

        uint64_t *f_euc = do_pw ? (uint64_t *)xmalloc(n * sizeof(uint64_t)) : NULL;
        uint64_t *f_brl = do_pw ? (uint64_t *)xmalloc(n * sizeof(uint64_t)) : NULL;
        uint64_t *f_bat = (uint64_t *)xmalloc(n * sizeof(uint64_t));

        double euc_times[MAX_RUNS];
        double brl_times[MAX_RUNS];
        batch_gcd_stats_t bat_runs[MAX_RUNS];

        size_t n_euc = 0U, n_brl = 0U, n_bat = 0U;

        for (int r = 0; r < runs; r++) {
            if (do_pw) {
                double t0 = timer_now_ns();
                n_euc = pairwise_gcd_euclid(ds.moduli, n, f_euc);
                double t1 = timer_now_ns();
                euc_times[r] = (t1 - t0) * 1e-6;

                t0 = timer_now_ns();
                n_brl = pairwise_gcd_branchless(ds.moduli, n, f_brl);
                t1 = timer_now_ns();
                brl_times[r] = (t1 - t0) * 1e-6;
            }

            double t0 = timer_now_ns();
            n_bat = batch_gcd_scan_stats(ds.moduli, n, f_bat, &bat_runs[r]);
            double t1 = timer_now_ns();
            /* Keep wall-clock total synchronized with timer_portable.h */
            bat_runs[r].time_total_ms = (t1 - t0) * 1e-6;

            /* Mandatory verification on every run */
            if (n_bat != ds.n_weak_true) {
                fprintf(stderr, "ERROR [N=%llu]: batch found %llu != true %llu\n",
                        (unsigned long long)n, (unsigned long long)n_bat,
                        (unsigned long long)ds.n_weak_true);
                free(f_euc); free(f_brl); free(f_bat);
                rsa_dataset_free(&ds);
                fclose(csv);
                return 1;
            }
            if (do_pw) {
                if (n_bat != n_euc || n_bat != n_brl ||
                    memcmp(f_bat, f_euc, n * sizeof(uint64_t)) != 0 ||
                    memcmp(f_bat, f_brl, n * sizeof(uint64_t)) != 0) {
                    fprintf(stderr,
                            "ERROR [N=%llu]: mismatch batch=%llu euclid=%llu branchless=%llu\n",
                            (unsigned long long)n, (unsigned long long)n_bat,
                            (unsigned long long)n_euc, (unsigned long long)n_brl);
                    free(f_euc); free(f_brl); free(f_bat);
                    rsa_dataset_free(&ds);
                    fclose(csv);
                    return 1;
                }
            }
        }

        batch_gcd_stats_t bat_med = median_batch_stats(bat_runs, runs);

        if (do_pw) {
            double euc_ms = median_of(euc_times, runs);
            double brl_ms = median_of(brl_times, runs);
            double sp_euc = euc_ms / bat_med.time_total_ms;
            double sp_brl = brl_ms / bat_med.time_total_ms;

            printf("%-6llu %5llu %8llu %4llu | %10.3f %10.3f | %10.3f (%8.3f + %8.3f + %6.3f) | %7.2fx %7.2fx\n",
                   (unsigned long long)n,
                   (unsigned long long)n_bat,
                   (unsigned long long)bat_med.root_bits,
                   (unsigned long long)bat_med.tree_levels,
                   euc_ms, brl_ms,
                   bat_med.time_total_ms,
                   bat_med.time_product_ms,
                   bat_med.time_remainder_ms,
                   bat_med.time_leaf_ms,
                   sp_euc, sp_brl);

            fprintf(csv,
                    "%llu,%llu,%llu,%llu,%llu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.4f,%.4f\n",
                    (unsigned long long)n,
                    (unsigned long long)seed,
                    (unsigned long long)n_bat,
                    (unsigned long long)bat_med.root_bits,
                    (unsigned long long)bat_med.tree_levels,
                    euc_ms, brl_ms,
                    bat_med.time_total_ms,
                    bat_med.time_product_ms,
                    bat_med.time_remainder_ms,
                    bat_med.time_leaf_ms,
                    sp_euc, sp_brl);
        } else {
            printf("%-6llu %5llu %8llu %4llu | %10s %10s | %10.3f (%8.3f + %8.3f + %6.3f) | %8s %8s\n",
                   (unsigned long long)n,
                   (unsigned long long)n_bat,
                   (unsigned long long)bat_med.root_bits,
                   (unsigned long long)bat_med.tree_levels,
                   "NA", "NA",
                   bat_med.time_total_ms,
                   bat_med.time_product_ms,
                   bat_med.time_remainder_ms,
                   bat_med.time_leaf_ms,
                   "NA", "NA");

            fprintf(csv,
                    "%llu,%llu,%llu,%llu,%llu,NA,NA,%.3f,%.3f,%.3f,%.3f,NA,NA\n",
                    (unsigned long long)n,
                    (unsigned long long)seed,
                    (unsigned long long)n_bat,
                    (unsigned long long)bat_med.root_bits,
                    (unsigned long long)bat_med.tree_levels,
                    bat_med.time_total_ms,
                    bat_med.time_product_ms,
                    bat_med.time_remainder_ms,
                    bat_med.time_leaf_ms);
        }
        fflush(stdout);

        free(f_euc);
        free(f_brl);
        free(f_bat);
        rsa_dataset_free(&ds);
    }

    fclose(csv);

    double total_s = (timer_now_ns() - t_bench_all0) * 1e-9;
    printf("\nAll verification checks PASSED (0 mismatches across all N).\n");
    printf("Total benchmark elapsed time: %.2f s\n", total_s);
    printf("CSV written (LF): %s\n", csv_path);
    return 0;
}
