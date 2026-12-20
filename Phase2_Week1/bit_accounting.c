/* Week 1 - Detailed bit-level operation accounting (Euclid vs Binary GCD)
   - Synchronized datasets with bench.c: NPAIRS = 1000, SEED = 20261218ULL
   - 4 input categories from inputs.c: random, coprime, structured, fibonacci (32-bit & 64-bit)
   - Counts exact operations matching gcd.c logic:
       Euclid     : modulo (%), comparisons (b != 0)
       Binary GCD : right shift (>>), left shift (<<), subtract (-),
                    bitwise AND (&), swap, comparisons
   - Cross-checks 100% GCD agreement between instrumented & reference gcd.c functions
   - Exports summary to bit_accounting_summary.csv and prints summary table to terminal
*/

#include <stdio.h>
#include <stdint.h>
#include "gcd.h"
#include "inputs.h"

#define NPAIRS 1000
#define SEED   20261218ULL

typedef struct {
    uint64_t mod;
    uint64_t cmp;
} EuclidOps;

typedef struct {
    uint64_t rshift;
    uint64_t lshift;
    uint64_t sub;
    uint64_t bitand;
    uint64_t swap;
    uint64_t cmp;
} BinaryOps;

static uint64_t A[NPAIRS], B[NPAIRS];

static uint32_t euclid32_count(uint32_t a, uint32_t b, EuclidOps *ops)
{
    while (1) {
        ops->cmp++;
        if (b == 0) break;
        uint32_t r = a % b;
        ops->mod++;
        a = b;
        b = r;
    }
    return a;
}

static uint64_t euclid64_count(uint64_t a, uint64_t b, EuclidOps *ops)
{
    while (1) {
        ops->cmp++;
        if (b == 0) break;
        uint64_t r = a % b;
        ops->mod++;
        a = b;
        b = r;
    }
    return a;
}

static uint32_t binary32_count(uint32_t a, uint32_t b, BinaryOps *ops)
{
    ops->cmp++;
    if (a == 0) return b;
    ops->cmp++;
    if (b == 0) return a;

    int k = 0;
    while (1) {
        ops->bitand++;
        ops->cmp++;
        if (((a | b) & 1u) != 0) break;
        a >>= 1;
        b >>= 1;
        ops->rshift += 2;
        k++;
    }
    while (1) {
        ops->bitand++;
        ops->cmp++;
        if ((a & 1u) != 0) break;
        a >>= 1;
        ops->rshift++;
    }

    while (1) {
        ops->cmp++;
        if (b == 0) break;
        while (1) {
            ops->bitand++;
            ops->cmp++;
            if ((b & 1u) != 0) break;
            b >>= 1;
            ops->rshift++;
        }
        ops->cmp++;
        if (a > b) {
            uint32_t t = a;
            a = b;
            b = t;
            ops->swap++;
        }
        b -= a;
        ops->sub++;
    }
    ops->lshift++;
    return a << k;
}

static uint64_t binary64_count(uint64_t a, uint64_t b, BinaryOps *ops)
{
    ops->cmp++;
    if (a == 0) return b;
    ops->cmp++;
    if (b == 0) return a;

    int k = 0;
    while (1) {
        ops->bitand++;
        ops->cmp++;
        if (((a | b) & 1ULL) != 0) break;
        a >>= 1;
        b >>= 1;
        ops->rshift += 2;
        k++;
    }
    while (1) {
        ops->bitand++;
        ops->cmp++;
        if ((a & 1ULL) != 0) break;
        a >>= 1;
        ops->rshift++;
    }

    while (1) {
        ops->cmp++;
        if (b == 0) break;
        while (1) {
            ops->bitand++;
            ops->cmp++;
            if ((b & 1ULL) != 0) break;
            b >>= 1;
            ops->rshift++;
        }
        ops->cmp++;
        if (a > b) {
            uint64_t t = a;
            a = b;
            b = t;
            ops->swap++;
        }
        b -= a;
        ops->sub++;
    }
    ops->lshift++;
    return a << k;
}

int main(void)
{
    FILE *csv = fopen("bit_accounting_summary.csv", "w");
    if (!csv) {
        printf("cannot open bit_accounting_summary.csv\n");
        return 1;
    }

    fprintf(csv,
            "bits,category,pairs,matches,match_pct,"
            "euclid_avg_mod,euclid_avg_cmp,euclid_avg_total,"
            "bin_avg_rshift,bin_avg_lshift,bin_avg_sub,bin_avg_and,bin_avg_swap,bin_avg_cmp,bin_avg_total,"
            "ratio_bin_total_per_euclid_mod\n");

    uint64_t total_pairs = 0;
    uint64_t total_mismatches = 0;

    printf("===============================================================================================================\n");
    printf("BIT-LEVEL OPERATION ACCOUNTING (Euclid vs Binary GCD)\n");
    printf("Pairs per category: %d | Seed: %llu (synchronized with bench.c)\n",
           NPAIRS, (unsigned long long)SEED);
    printf("===============================================================================================================\n\n");

    printf("%-4s %-11s | %7s %7s | %7s %6s %7s %7s %6s %7s | %8s | %6s\n",
           "bits", "category",
           "E:%", "E:cmp",
           "B:>>", "B:<<", "B:-", "B:&", "B:swp", "B:cmp",
           "Btot/E%", "match");
    printf("-----------------+-----------------+---------------------------------------------------+----------+-------\n");

    for (int bits = 32; bits <= 64; bits += 32) {
        for (int cat = 0; cat < NUM_CATS; cat++) {
            rng_seed(SEED + (uint64_t)cat);
            make_pairs(cat, bits, NPAIRS, A, B);

            EuclidOps eops = { 0, 0 };
            BinaryOps bops = { 0, 0, 0, 0, 0, 0 };
            uint64_t matches = 0;

            for (int i = 0; i < NPAIRS; i++) {
                uint64_t g_e_inst, g_b_inst, g_e_ref, g_b_ref;
                if (bits == 32) {
                    uint32_t a32 = (uint32_t)A[i];
                    uint32_t b32 = (uint32_t)B[i];
                    g_e_inst = euclid32_count(a32, b32, &eops);
                    g_b_inst = binary32_count(a32, b32, &bops);
                    g_e_ref  = euclid32(a32, b32);
                    g_b_ref  = binary32(a32, b32);
                } else {
                    g_e_inst = euclid64_count(A[i], B[i], &eops);
                    g_b_inst = binary64_count(A[i], B[i], &bops);
                    g_e_ref  = euclid64(A[i], B[i]);
                    g_b_ref  = binary64(A[i], B[i]);
                }

                if (g_e_inst == g_b_inst && g_e_inst == g_e_ref && g_b_inst == g_b_ref) {
                    matches++;
                } else {
                    total_mismatches++;
                    printf("MISMATCH (%d-bit %s #%d): a=%llu b=%llu e_inst=%llu b_inst=%llu e_ref=%llu b_ref=%llu\n",
                           bits, CAT_NAMES[cat], i,
                           (unsigned long long)A[i], (unsigned long long)B[i],
                           (unsigned long long)g_e_inst, (unsigned long long)g_b_inst,
                           (unsigned long long)g_e_ref, (unsigned long long)g_b_ref);
                }
            }

            total_pairs += NPAIRS;

            double n = (double)NPAIRS;
            double e_mod = (double)eops.mod / n;
            double e_cmp = (double)eops.cmp / n;
            double e_tot = (double)(eops.mod + eops.cmp) / n;

            double b_rsh = (double)bops.rshift / n;
            double b_lsh = (double)bops.lshift / n;
            double b_sub = (double)bops.sub / n;
            double b_and = (double)bops.bitand / n;
            double b_swp = (double)bops.swap / n;
            double b_cmp = (double)bops.cmp / n;
            double b_tot = b_rsh + b_lsh + b_sub + b_and + b_swp + b_cmp;

            double ratio = (e_mod > 0.0) ? (b_tot / e_mod) : 0.0;
            double match_pct = 100.0 * (double)matches / n;

            fprintf(csv,
                    "%d,%s,%d,%llu,%.2f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
                    bits, CAT_NAMES[cat], NPAIRS, (unsigned long long)matches, match_pct,
                    e_mod, e_cmp, e_tot,
                    b_rsh, b_lsh, b_sub, b_and, b_swp, b_cmp, b_tot,
                    ratio);

            printf("%-4d %-11s | %7.2f %7.2f | %7.2f %6.2f %7.2f %7.2f %6.2f %7.2f | %8.2f | %5.1f%%\n",
                   bits, CAT_NAMES[cat],
                   e_mod, e_cmp,
                   b_rsh, b_lsh, b_sub, b_and, b_swp, b_cmp,
                   ratio, match_pct);
        }
        if (bits == 32) {
            printf("-----------------+-----------------+---------------------------------------------------+----------+-------\n");
        }
    }

    fclose(csv);

    printf("\nGCD cross-check: %llu/%llu pairs matched (%.2f%%) -> %s\n",
           (unsigned long long)(total_pairs - total_mismatches),
           (unsigned long long)total_pairs,
           100.0 * (double)(total_pairs - total_mismatches) / (double)total_pairs,
           total_mismatches == 0 ? "PASS" : "FAIL");
    printf("CSV written: bit_accounting_summary.csv\n");

    return total_mismatches != 0;
}
