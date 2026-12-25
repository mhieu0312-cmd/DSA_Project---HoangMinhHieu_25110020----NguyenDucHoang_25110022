/* Phase2_Week3 - Comprehensive Unit & Cross-Verification Tests for Batch GCD
   Verifies:
   1. bigint.c self-test suite (Karatsuba vs schoolbook, Newton-Barrett vs Knuth D)
   2. Manual edge cases (n = 0, 1, 2, 3, 5, 7 — odd & even):
      - All safe keys
      - Single shared-prime pair
      - 4-key cluster sharing one prime
      - Exact duplicate keys (N_i == N_j) & duplicate + shared factor
      - Double-factor exposure (key N_0 = p*q shares p with N_1 and q with N_2)
   3. 100% cross-verification of batch_gcd_scan vs pairwise_gcd_euclid vs
      pairwise_gcd_branchless on rsa_dataset_generate() for N = 64, 256, 1024, 2048:
      - 0 false positives, 0 false negatives, exact factors_out[] agreement
      - 100% RSA private key recovery & encrypt/decrypt verification via rsa_recover_and_verify()
   4. Deterministic byte-exact CSV export: batch_gcd_verify.csv (binary mode LF '\n', no timings)
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#include "bigint.h"
#include "batch_gcd.h"
#include "rsa_dataset.h"
#include "pairwise_gcd.h"

#define TEST_SEED_BASE 20261225ULL
#define TEST_WEAK_RATIO 0.05

static int g_pass = 0;
static int g_fail = 0;

static void check(int cond, const char *desc)
{
    if (cond) {
        g_pass++;
    } else {
        g_fail++;
        printf("  FAIL: %s\n", desc);
    }
}

static void *xmalloc(size_t bytes)
{
    void *p = malloc(bytes ? bytes : 1U);
    if (!p) {
        fprintf(stderr, "batch_gcd_test: out of memory\n");
        exit(1);
    }
    return p;
}

static void test_manual_edges(void)
{
    printf("\n[Section 2] Manual Edge Cases (n = 0, 1, 2, 3, 5, 7)\n");

    /* n = 0 */
    {
        uint64_t dummy[1] = { 999ULL };
        batch_gcd_stats_t st;
        size_t w = batch_gcd_scan_stats(dummy, 0U, dummy, &st);
        check(w == 0U && st.tree_levels == 0U && st.root_bits == 0U, "n = 0 returns 0");
    }

    /* n = 1 */
    {
        const uint64_t m1[1] = { 77ULL };
        uint64_t f1[1] = { 123ULL };
        batch_gcd_stats_t st;
        size_t w = batch_gcd_scan_stats(m1, 1U, f1, &st);
        check(w == 0U && f1[0] == 0ULL && st.tree_levels == 1U, "n = 1 returns 0 and factors_out[0] = 0");
    }

    /* n = 2: all safe (7*11, 13*17) */
    {
        const uint64_t m[2] = { 77ULL, 221ULL };
        uint64_t fb[2], fe[2];
        size_t wb = batch_gcd_scan(m, 2U, fb);
        size_t we = pairwise_gcd_euclid(m, 2U, fe);
        check(wb == 0U && we == 0U && memcmp(fb, fe, sizeof(fb)) == 0, "n = 2 all safe");
    }

    /* n = 2: 1 shared prime pair (7*11, 7*13) */
    {
        const uint64_t m[2] = { 77ULL, 91ULL };
        uint64_t fb[2], fe[2];
        size_t wb = batch_gcd_scan(m, 2U, fb);
        size_t we = pairwise_gcd_euclid(m, 2U, fe);
        check(wb == 2U && we == 2U && fb[0] == 7ULL && fb[1] == 7ULL &&
              memcmp(fb, fe, sizeof(fb)) == 0, "n = 2 shared prime pair");
    }

    /* n = 2: exact duplicate keys (N_0 == N_1 = 61*53 = 3233) */
    {
        const uint64_t m[2] = { 3233ULL, 3233ULL };
        uint64_t fb[2], fp[2];
        size_t wb = batch_gcd_scan(m, 2U, fb);
        size_t wp = pairwise_gcd_branchless(m, 2U, fp);
        check(wb == 2U && wp == 2U && fb[0] == 3233ULL && fb[1] == 3233ULL &&
              memcmp(fb, fp, sizeof(fb)) == 0, "n = 2 exact duplicate keys N_i == N_j");
    }

    /* n = 3 (odd): duplicate + shared prime ({77, 77, 91}) */
    {
        const uint64_t m[3] = { 77ULL, 77ULL, 91ULL };
        uint64_t fb[3], fe[3], fp[3];
        size_t wb = batch_gcd_scan(m, 3U, fb);
        size_t we = pairwise_gcd_euclid(m, 3U, fe);
        size_t wp = pairwise_gcd_branchless(m, 3U, fp);
        check(wb == 3U && we == 3U && wp == 3U &&
              fb[0] == 77ULL && fb[1] == 77ULL && fb[2] == 7ULL &&
              memcmp(fb, fe, sizeof(fb)) == 0 && memcmp(fb, fp, sizeof(fb)) == 0,
              "n = 3 odd: duplicate + shared factor prioritizes N_i");
    }

    /* n = 5 (odd): cluster of 4 keys sharing prime 7 + 1 safe key */
    {
        /* 7*11=77, 7*13=91, 19*23=437 (safe), 7*17=119, 7*29=203 */
        const uint64_t m[5] = { 77ULL, 91ULL, 437ULL, 119ULL, 203ULL };
        uint64_t fb[5], fe[5], fp[5];
        size_t wb = batch_gcd_scan(m, 5U, fb);
        size_t we = pairwise_gcd_euclid(m, 5U, fe);
        size_t wp = pairwise_gcd_branchless(m, 5U, fp);
        check(wb == 4U && we == 4U && wp == 4U &&
              fb[0] == 7ULL && fb[1] == 7ULL && fb[2] == 0ULL && fb[3] == 7ULL && fb[4] == 7ULL &&
              memcmp(fb, fe, sizeof(fb)) == 0 && memcmp(fb, fp, sizeof(fb)) == 0,
              "n = 5 odd: 4-key shared cluster + 1 safe key");
    }

    /* n = 7 (odd): mixed duplicates (3233, 3233), 3-key cluster sharing 71, 2 safe keys */
    {
        /* 71*73=5183, 71*79=5609, 71*83=5893; safe: 89*97=8633, 101*103=10403 */
        const uint64_t m[7] = { 5183ULL, 8633ULL, 3233ULL, 5609ULL, 10403ULL, 3233ULL, 5893ULL };
        uint64_t fb[7], fe[7], fp[7];
        size_t wb = batch_gcd_scan(m, 7U, fb);
        size_t we = pairwise_gcd_euclid(m, 7U, fe);
        size_t wp = pairwise_gcd_branchless(m, 7U, fp);
        check(wb == 5U && we == 5U && wp == 5U &&
              fb[0] == 71ULL && fb[1] == 0ULL && fb[2] == 3233ULL && fb[3] == 71ULL &&
              fb[4] == 0ULL && fb[5] == 3233ULL && fb[6] == 71ULL &&
              memcmp(fb, fe, sizeof(fb)) == 0 && memcmp(fb, fp, sizeof(fb)) == 0,
              "n = 7 odd: mixed duplicate pair + 3-key cluster + 2 safe keys");
    }

    /* n = 5 (odd): double-factor exposure — N_0 = 61*53 = 3233 shares 61 with N_1 and 53 with N_2.
       Per Heninger et al. (2012) Sec 3.3:
         - Batch GCD computes R_0 = P mod N_0^2 == 0 => q_0 = 0 => g_0 = gcd(N_0, 0) = N_0 (signals
           full exposure: either duplicate key or both p and q leaked).
         - N_1 gets factor 61, N_2 gets factor 53, safe keys N_3, N_4 get 0.
         - Dividing N_0 by leaked factor 61 from the weak set recovers both primes and d = 2753! */
    {
        const uint64_t m[5] = {
            61ULL * 53ULL,  /* 3233: both p=61 and q=53 exposed */
            61ULL * 67ULL,  /* 4087: shares p=61 with N_0 */
            53ULL * 71ULL,  /* 3763: shares q=53 with N_0 */
            73ULL * 79ULL,  /* 5767: safe */
            83ULL * 89ULL   /* 7387: safe */
        };
        uint64_t fb[5], fp[5];
        batch_gcd_stats_t st;
        size_t wb = batch_gcd_scan_stats(m, 5U, fb, &st);
        size_t wp = pairwise_gcd_branchless(m, 5U, fp);

        int same_weak_set = 1;
        for (size_t i = 0U; i < 5U; i++) {
            if ((fb[i] > 0ULL) != (fp[i] > 0ULL)) same_weak_set = 0;
        }
        uint64_t d = 0ULL;
        int recovered_from_cluster = (m[0] % fb[1] == 0ULL) &&
                                     rsa_recover_and_verify(m[0], 17ULL, fb[1], &d, 65ULL) &&
                                     (d == 2753ULL);
        check(wb == 3U && wp == 3U && same_weak_set &&
              fb[0] == m[0] && fb[1] == 61ULL && fb[2] == 53ULL && fb[3] == 0ULL && fb[4] == 0ULL &&
              fp[0] == 61ULL && st.n_full_zero_rem == 1U && st.n_proper_factors == 2U &&
              recovered_from_cluster,
              "n = 5 odd: double-factor exposure (R_0 == 0 => f_0 = N_0, factors 61 & 53 recover d)");
    }

    printf("  Manual edge cases completed (cumulative pass=%d, fail=%d)\n", g_pass, g_fail);
}

static void test_cross_verify_datasets(FILE *csv)
{
    printf("\n[Section 3] Cross-Verification: Batch GCD vs Pairwise Euclid & Branchless\n");
    printf("  %-6s %-10s %-6s %-6s %-6s %-6s %-5s %-8s %-6s %-8s %s\n",
           "N", "seed", "true", "euc", "brless", "batch", "match", "recov", "levels", "root_b", "status");

    const size_t sizes[] = { 64U, 256U, 1024U, 2048U };
    const size_t n_sizes = sizeof(sizes) / sizeof(sizes[0]);

    for (size_t si = 0U; si < n_sizes; si++) {
        size_t n = sizes[si];
        uint64_t seed = TEST_SEED_BASE + (uint64_t)n;

        rsa_dataset_t ds;
        if (rsa_dataset_generate(&ds, n, seed, TEST_WEAK_RATIO) != 0) {
            check(0, "rsa_dataset_generate failed");
            continue;
        }

        uint64_t *f_euc = (uint64_t *)xmalloc(n * sizeof(uint64_t));
        uint64_t *f_brl = (uint64_t *)xmalloc(n * sizeof(uint64_t));
        uint64_t *f_bat = (uint64_t *)xmalloc(n * sizeof(uint64_t));

        size_t n_euc = pairwise_gcd_euclid(ds.moduli, n, f_euc);
        size_t n_brl = pairwise_gcd_branchless(ds.moduli, n, f_brl);
        batch_gcd_stats_t st;
        size_t n_bat = batch_gcd_scan_stats(ds.moduli, n, f_bat, &st);

        int exact_match = (n_bat == ds.n_weak_true) &&
                          (n_euc == n_bat) &&
                          (n_brl == n_bat) &&
                          (memcmp(f_bat, f_euc, n * sizeof(uint64_t)) == 0) &&
                          (memcmp(f_bat, f_brl, n * sizeof(uint64_t)) == 0);

        size_t fp_count = 0U, fn_count = 0U;
        size_t proper_count = 0U, recovered_ok = 0U, dup_rejected_ok = 0U, dup_count = 0U;

        for (size_t i = 0U; i < n; i++) {
            int detected = (f_bat[i] > 0ULL) ? 1 : 0;
            if (detected && !ds.is_weak[i]) fp_count++;
            if (!detected && ds.is_weak[i]) fn_count++;

            if (f_bat[i] > 1ULL && f_bat[i] < ds.moduli[i]) {
                proper_count++;
                uint64_t d = 0ULL;
                uint64_t msg = 0x123456789ULL + (uint64_t)i;
                if (rsa_recover_and_verify(ds.moduli[i], RSA_PUBLIC_E, f_bat[i], &d, msg)) {
                    recovered_ok++;
                }
            } else if (f_bat[i] == ds.moduli[i]) {
                dup_count++;
                if (rsa_recover_and_verify(ds.moduli[i], RSA_PUBLIC_E, f_bat[i], NULL, 42ULL) == 0) {
                    dup_rejected_ok++;
                }
            }
        }

        int row_ok = exact_match && (fp_count == 0U) && (fn_count == 0U) &&
                     (recovered_ok == proper_count) && (dup_rejected_ok == dup_count);

        check(exact_match, "batch_gcd_scan matches pairwise_gcd_euclid & branchless 100%");
        check(fp_count == 0U && fn_count == 0U, "0 false positives & 0 false negatives");
        check(recovered_ok == proper_count, "100% proper leaked factors recover & decrypt RSA");
        check(dup_rejected_ok == dup_count, "duplicate keys cleanly rejected by rsa_recover_and_verify");

        printf("  %-6llu %-10llu %-6llu %-6llu %-6llu %-6llu %-5d %3llu/%-4llu %-6llu %-8llu %s\n",
               (unsigned long long)n,
               (unsigned long long)seed,
               (unsigned long long)ds.n_weak_true,
               (unsigned long long)n_euc,
               (unsigned long long)n_brl,
               (unsigned long long)n_bat,
               exact_match ? 1 : 0,
               (unsigned long long)recovered_ok,
               (unsigned long long)proper_count,
               (unsigned long long)st.tree_levels,
               (unsigned long long)st.root_bits,
               row_ok ? "PASS" : "FAIL");

        fprintf(csv, "%llu,%llu,%llu,%llu,%llu,%llu,%d,%llu,%llu,%llu\n",
                (unsigned long long)n,
                (unsigned long long)seed,
                (unsigned long long)ds.n_weak_true,
                (unsigned long long)n_euc,
                (unsigned long long)n_brl,
                (unsigned long long)n_bat,
                exact_match ? 1 : 0,
                (unsigned long long)recovered_ok,
                (unsigned long long)st.tree_levels,
                (unsigned long long)st.root_bits);

        free(f_euc);
        free(f_brl);
        free(f_bat);
        rsa_dataset_free(&ds);
    }
}

int main(void)
{
    printf("===========================================================================\n");
    printf("PHASE2_WEEK3 - BATCH GCD VERIFICATION SUITE (Heninger et al. 2012)\n");
    printf("===========================================================================\n\n");

    printf("[Section 1] Running bigint.c built-in self-test...\n");
    check(bi_run_selftest() == 0, "bi_run_selftest() passed");

    test_manual_edges();

    /* Open in binary mode ("wb") for deterministic LF ('\n') across Windows & Ubuntu Linux */
    FILE *csv = fopen("batch_gcd_verify.csv", "wb");
    if (!csv) {
        fprintf(stderr, "ERROR: cannot open batch_gcd_verify.csv for writing\n");
        return 1;
    }
    fprintf(csv,
            "n_keys,seed,n_weak_true,n_found_euclid,n_found_branchless,"
            "n_found_batch,exact_match,recovered_verified,tree_levels,root_bits\n");

    test_cross_verify_datasets(csv);

    fclose(csv);

    printf("\n===========================================================================\n");
    printf("OVERALL BATCH GCD TEST: %s (%d passed, %d failed)\n",
           g_fail == 0 ? "100% PASS" : "FAILED", g_pass, g_fail);
    printf("Deterministic CSV written (LF): batch_gcd_verify.csv\n");
    printf("===========================================================================\n");

    return g_fail != 0;
}
