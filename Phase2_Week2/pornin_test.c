/* Phase2_Week2 - Comprehensive Correctness & Appendix A Proof Verification
   Thomas Pornin (2020), "Optimized Binary GCD for Modular Inversion" (IACR ePrint 2020/972)

   Tests:
   1. 255-bit prime field p = 2^255 - 19:
      - Fixed vectors: {0, 1, 2, 3, 19, p-2, p-1, 2^128, 2^254 (worst case), p}
      - 10,000 random vectors (xorshift64*, fixed seed = 20261222)
      - Verifies (x * y) mod p == 1 (or 0 when y == 0 mod p)
      - Cross-checks 100% agreement among modinv_flt_25519, modinv_classic_ebgcd_25519,
        modinv_pornin_25519, and modinv_pornin_25519_trace
   2. General odd 64-bit moduli (k = 20, 2k = 40 < 64):
      - Prime & composite odd moduli: 3, 15, 10^9+7, (10^9+7)(10^9+9), 2^64-59, 2^64-1
      - Explicit non-invertible elements (gcd(y, m) > 1 -> must return 0) & invalid moduli
      - Random stress samples across all moduli
   3. Appendix A bit-length reduction verification (len(a) + len(b) decreases by >= k - 1
      per non-terminating outer iteration) for both 255-bit (k=31, k-1=30) and 64-bit (k=20, k-1=19).
   4. Deterministic CSV export: pornin_proof_verify.csv (binary mode LF '\n', zero timestamps/timings).
*/

#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include "pornin_25519.h"

#define TEST_SEED       20261222ULL
#define NUM_RAND_25519  10000
#define LOG_RAND_25519  20
#define NUM_RAND_U64    2000
#define LOG_RAND_U64    10

/* Deterministic xorshift64* PRNG (same algorithm as Phase2_Week1/inputs.c) */
static uint64_t rng_state = TEST_SEED;

static void rng_seed(uint64_t seed)
{
    rng_state = seed ? seed : 88172645463325252ULL;
}

static uint64_t rng_next(void)
{
    rng_state ^= rng_state >> 12;
    rng_state ^= rng_state << 25;
    rng_state ^= rng_state >> 27;
    return rng_state * 2685821657736338717ULL;
}

static u256_t rng_u255_mod_p(void)
{
    u256_t x;
    x.v[0] = rng_next();
    x.v[1] = rng_next();
    x.v[2] = rng_next();
    x.v[3] = rng_next() & 0x7FFFFFFFFFFFFFFFULL;
    fe25519_reduce(&x, &x);
    return x;
}

static uint64_t gcd_u64(uint64_t a, uint64_t b)
{
    while (b != 0ULL) {
        uint64_t r = a % b;
        a = b;
        b = r;
    }
    return a;
}

static void write_proof_csv_rows(FILE *csv, int width_bits, int k, int inner_steps,
                                 const char *case_name,
                                 const pornin_proof_step_t *steps, int n_outer)
{
    for (int i = 0; i < n_outer; i++) {
        fprintf(csv, "%d,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
                width_bits, k, inner_steps, case_name,
                steps[i].outer_iter,
                steps[i].len_a_before,
                steps[i].len_b_before,
                steps[i].sum_before,
                steps[i].len_a_after,
                steps[i].len_b_after,
                steps[i].sum_after,
                steps[i].reduction,
                inner_steps,
                steps[i].active,
                steps[i].bound_ok);
    }
}

typedef struct {
    uint64_t total_steps;
    uint64_t nonterm_active_steps;
    uint64_t violations;
    int      min_nonterm_reduction;
} ProofStats;

static void stats_init(ProofStats *st)
{
    st->total_steps = 0;
    st->nonterm_active_steps = 0;
    st->violations = 0;
    st->min_nonterm_reduction = 1000000;
}

static void stats_update(ProofStats *st, const pornin_proof_step_t *steps, int n_outer)
{
    for (int i = 0; i < n_outer; i++) {
        st->total_steps++;
        if (steps[i].active && steps[i].len_a_after > 0) {
            st->nonterm_active_steps++;
            if (steps[i].reduction < st->min_nonterm_reduction) {
                st->min_nonterm_reduction = steps[i].reduction;
            }
        }
        if (!steps[i].bound_ok) {
            st->violations++;
        }
    }
}

static int check_25519_case(const char *label, const u256_t *y,
                            ProofStats *st, FILE *csv, const char *csv_name,
                            pornin_proof_step_t *capture_steps)
{
    u256_t one = u256_from_u64(1ULL);
    u256_t y_red, x_flt, x_cls, x_prn, x_trc, prod;
    pornin_proof_step_t steps[PORNIN_25519_OUTER_STEPS];

    fe25519_reduce(&y_red, y);

    modinv_flt_25519(&x_flt, y);
    modinv_classic_ebgcd_25519(&x_cls, y);
    modinv_pornin_25519(&x_prn, y);
    modinv_pornin_25519_trace(&x_trc, y, steps);

    if (capture_steps) {
        for (int i = 0; i < PORNIN_25519_OUTER_STEPS; i++) {
            capture_steps[i] = steps[i];
        }
    }

    int ok = 1;
    if (!u256_equal(&x_flt, &x_cls) ||
        !u256_equal(&x_flt, &x_prn) ||
        !u256_equal(&x_flt, &x_trc)) {
        printf("FAIL [%s]: algorithm outputs disagree!\n", label);
        ok = 0;
    }

    if (u256_is_zero(&y_red)) {
        if (!u256_is_zero(&x_prn)) {
            printf("FAIL [%s]: expected 0 for y == 0 mod p\n", label);
            ok = 0;
        }
    } else {
        fe25519_mul(&prod, &y_red, &x_prn);
        if (!u256_equal(&prod, &one)) {
            printf("FAIL [%s]: (x * y) mod p != 1\n", label);
            ok = 0;
        }
    }

    if (!u256_is_zero(&y_red)) {
        stats_update(st, steps, PORNIN_25519_OUTER_STEPS);
        for (int i = 0; i < PORNIN_25519_OUTER_STEPS; i++) {
            if (!steps[i].bound_ok) {
                printf("FAIL [%s]: Appendix A violated at outer_iter=%d (reduction=%d < %d)\n",
                       label, steps[i].outer_iter, steps[i].reduction, PORNIN_25519_INNER_STEPS);
                ok = 0;
            }
        }
        if (csv && csv_name) {
            write_proof_csv_rows(csv, 255, PORNIN_25519_K, PORNIN_25519_INNER_STEPS,
                                 csv_name, steps, PORNIN_25519_OUTER_STEPS);
        }
    }

    return ok;
}

static int check_u64_case(uint64_t y, uint64_t m, ProofStats *st,
                          FILE *csv, const char *csv_name,
                          uint64_t *inv_count, uint64_t *noninv_count)
{
    pornin_proof_step_t steps[PORNIN_U64_OUTER_STEPS];
    uint64_t x1 = pornin_modinv_u64(y, m);
    uint64_t x2 = pornin_modinv_u64_trace(y, m, steps);
    int ok = 1;

    if (x1 != x2) {
        printf("FAIL [u64]: pornin_modinv_u64 != trace for y=%" PRIu64 ", m=%" PRIu64 "\n", y, m);
        ok = 0;
    }

    if (m < 3ULL || (m & 1ULL) == 0ULL) {
        if (x1 != 0ULL) {
            printf("FAIL [u64]: invalid modulus m=%" PRIu64 " returned %" PRIu64 "\n", m, x1);
            ok = 0;
        }
        return ok;
    }

    uint64_t y_mod = y % m;
    uint64_t g = gcd_u64(y_mod, m);
    if (g == 1ULL) {
        if (inv_count) (*inv_count)++;
        if (x1 == 0ULL || x1 >= m || (uint64_t)(((__uint128_t)x1 * y_mod) % m) != 1ULL) {
            printf("FAIL [u64]: bad inverse y=%" PRIu64 ", m=%" PRIu64 ", x=%" PRIu64 "\n",
                   y, m, x1);
            ok = 0;
        }
    } else {
        if (noninv_count) (*noninv_count)++;
        if (x1 != 0ULL) {
            printf("FAIL [u64]: non-invertible y=%" PRIu64 ", m=%" PRIu64 " (gcd=%" PRIu64 ") returned %" PRIu64 "\n",
                   y, m, g, x1);
            ok = 0;
        }
    }

    if (y_mod != 0ULL) {
        stats_update(st, steps, PORNIN_U64_OUTER_STEPS);
        for (int i = 0; i < PORNIN_U64_OUTER_STEPS; i++) {
            if (!steps[i].bound_ok) {
                printf("FAIL [u64]: Appendix A violated (y=%" PRIu64 ", m=%" PRIu64 ", iter=%d, red=%d)\n",
                       y, m, steps[i].outer_iter, steps[i].reduction);
                ok = 0;
            }
        }
        if (csv && csv_name) {
            write_proof_csv_rows(csv, 64, PORNIN_U64_K, PORNIN_U64_INNER_STEPS,
                                 csv_name, steps, PORNIN_U64_OUTER_STEPS);
        }
    }

    return ok;
}

int main(void)
{
    /* Open in binary mode ("wb") so line endings are strictly LF ('\n') on Windows & Linux */
    FILE *csv = fopen("pornin_proof_verify.csv", "wb");
    if (!csv) {
        printf("ERROR: cannot open pornin_proof_verify.csv for writing\n");
        return 1;
    }

    fprintf(csv,
            "width_bits,k,inner_steps,case_name,outer_iter,"
            "len_a_before,len_b_before,sum_before,"
            "len_a_after,len_b_after,sum_after,"
            "reduction,min_required,active,bound_ok\n");

    int total_fails = 0;
    ProofStats stats_255, stats_64;
    stats_init(&stats_255);
    stats_init(&stats_64);

    printf("===========================================================================\n");
    printf("PORNIN (2020) MODULAR INVERSION - CORRECTNESS & APPENDIX A VERIFICATION\n");
    printf("===========================================================================\n\n");

    /* -----------------------------------------------------------------------
       1. Fixed 255-bit vectors modulo p = 2^255 - 19
       ----------------------------------------------------------------------- */
    typedef struct {
        const char *name;
        const char *csv_name;
        u256_t      y;
    } Fixed255Case;

    u256_t p_minus_1 = P25519; p_minus_1.v[0] -= 1ULL;
    u256_t p_minus_2 = P25519; p_minus_2.v[0] -= 2ULL;
    u256_t pow2_128  = { { 0ULL, 0ULL, 1ULL, 0ULL } };
    u256_t pow2_254  = { { 0ULL, 0ULL, 0ULL, 1ULL << 62 } };

    Fixed255Case fixed_cases[] = {
        { "y = 0",               NULL,                         u256_from_u64(0ULL)  },
        { "y = 1",               "fixed_25519_y_1",            u256_from_u64(1ULL)  },
        { "y = 2",               "fixed_25519_y_2",            u256_from_u64(2ULL)  },
        { "y = 3",               NULL,                         u256_from_u64(3ULL)  },
        { "y = 19",              NULL,                         u256_from_u64(19ULL) },
        { "y = p - 2",           NULL,                         p_minus_2            },
        { "y = p - 1",           "fixed_25519_y_p_minus_1",    p_minus_1            },
        { "y = 2^128",           NULL,                         pow2_128             },
        { "y = 2^254 (worst)",   "fixed_25519_y_2pow254_worst", pow2_254            },
        { "y = p (== 0 mod p)",  NULL,                         P25519               }
    };
    int n_fixed = (int)(sizeof(fixed_cases) / sizeof(fixed_cases[0]));
    int fixed_fails = 0;
    pornin_proof_step_t worst_steps[PORNIN_25519_OUTER_STEPS];

    printf("[1] 255-bit Fixed Vectors (p = 2^255 - 19): FLT vs Classic-509 vs Pornin-k31\n");
    for (int i = 0; i < n_fixed; i++) {
        pornin_proof_step_t *cap = (i == 8) ? worst_steps : NULL;
        int ok = check_25519_case(fixed_cases[i].name, &fixed_cases[i].y,
                                  &stats_255, csv, fixed_cases[i].csv_name, cap);
        if (!ok) fixed_fails++;
        printf("    %-22s : %s\n", fixed_cases[i].name, ok ? "PASS" : "FAIL");
    }
    printf("    Fixed 255-bit summary : %d/%d PASSED\n\n", n_fixed - fixed_fails, n_fixed);
    total_fails += fixed_fails;

    /* -----------------------------------------------------------------------
       2. 10,000 Random 255-bit vectors (xorshift64*, seed = 20261222)
       ----------------------------------------------------------------------- */
    rng_seed(TEST_SEED);
    int rand255_fails = 0;

    for (int i = 0; i < NUM_RAND_25519; i++) {
        u256_t y = rng_u255_mod_p();
        char cname[32];
        const char *csv_name = NULL;
        if (i < LOG_RAND_25519) {
            snprintf(cname, sizeof(cname), "rand_25519_%04d", i + 1);
            csv_name = cname;
        }
        char label[32];
        snprintf(label, sizeof(label), "rand255_%d", i + 1);
        if (!check_25519_case(label, &y, &stats_255, csv, csv_name, NULL)) {
            rand255_fails++;
        }
    }

    printf("[2] 255-bit Random Cross-Check (N = %d, xorshift64*, seed = %" PRIu64 ")\n",
           NUM_RAND_25519, (uint64_t)TEST_SEED);
    printf("    FLT == Classic == Pornin & (x*y) mod p == 1 : %d/%d PASSED\n\n",
           NUM_RAND_25519 - rand255_fails, NUM_RAND_25519);
    total_fails += rand255_fails;

    /* -----------------------------------------------------------------------
       3. General odd 64-bit moduli (prime & composite, k = 20, 2k = 40 < 64)
       ----------------------------------------------------------------------- */
    int u64_fails = 0;
    uint64_t u64_total = 0, u64_inv = 0, u64_noninv = 0;

    /* 3a. Invalid moduli (0, 1, even) must return 0 */
    uint64_t bad_mods[] = { 0ULL, 1ULL, 2ULL, 4ULL, 100ULL, 1ULL << 63 };
    int bad_mod_fails = 0;
    for (size_t i = 0; i < sizeof(bad_mods) / sizeof(bad_mods[0]); i++) {
        if (!check_u64_case(7ULL, bad_mods[i], &stats_64, NULL, NULL, NULL, NULL)) {
            bad_mod_fails++;
        }
    }
    u64_fails += bad_mod_fails;

    /* 3b. Exhaustive checks for m = 3 and composite m = 15 */
    for (uint64_t y = 0; y < 3ULL; y++) {
        u64_total++;
        if (!check_u64_case(y, 3ULL, &stats_64, NULL, NULL, &u64_inv, &u64_noninv)) u64_fails++;
    }
    for (uint64_t y = 0; y < 15ULL; y++) {
        u64_total++;
        if (!check_u64_case(y, 15ULL, &stats_64, NULL, NULL, &u64_inv, &u64_noninv)) u64_fails++;
    }

    /* 3c. Curated 64-bit prime & composite odd cases (logged to CSV) */
    const uint64_t M_PRIME_64 = 0xFFFFFFFFFFFFFFC5ULL; /* 2^64 - 59 (largest 64-bit prime) */
    const uint64_t M_COMP_64  = 0xFFFFFFFFFFFFFFFFULL; /* 2^64 - 1 = 3*5*17*257*641*65537*6700417 */
    const uint64_t M_SEMI_60  = 1000000007ULL * 1000000009ULL;

    typedef struct {
        const char *csv_name;
        uint64_t    y;
        uint64_t    m;
    } Fixed64Case;

    Fixed64Case fixed64[] = {
        { "u64_prime_2pow63_worst",       1ULL << 63,                    M_PRIME_64 },
        { "u64_prime_m_minus_1",          M_PRIME_64 - 1ULL,             M_PRIME_64 },
        { "u64_comp_2pow64m1_inv_2pow63", 1ULL << 63,                    M_COMP_64  },
        { "u64_comp_2pow64m1_noninv_f3",  3ULL * 5ULL * 17ULL * 1234567890123ULL, M_COMP_64 },
        { NULL,                           65537ULL * 99999999999ULL,     M_COMP_64  },
        { NULL,                           6700417ULL * 123456789ULL,     M_COMP_64  },
        { NULL,                           1000000007ULL * 424242ULL,     M_SEMI_60  },
        { NULL,                           1000000009ULL * 987654ULL,     M_SEMI_60  },
        { NULL,                           0ULL,                          M_COMP_64  },
        { NULL,                           1ULL,                          M_COMP_64  }
    };
    for (size_t i = 0; i < sizeof(fixed64) / sizeof(fixed64[0]); i++) {
        u64_total++;
        if (!check_u64_case(fixed64[i].y, fixed64[i].m, &stats_64,
                            csv, fixed64[i].csv_name, &u64_inv, &u64_noninv)) {
            u64_fails++;
        }
    }

    /* 3d. Random 64-bit stress tests across prime & composite odd moduli */
    uint64_t test_mods[] = {
        3ULL,
        15ULL,
        1000000007ULL,
        M_SEMI_60,
        M_PRIME_64,
        M_COMP_64
    };
    int n_mods = (int)(sizeof(test_mods) / sizeof(test_mods[0]));
    rng_seed(TEST_SEED ^ 0x6464646464646464ULL);

    int logged_u64 = 0;
    for (int mi = 0; mi < n_mods; mi++) {
        uint64_t m = test_mods[mi];
        for (int t = 0; t < NUM_RAND_U64; t++) {
            uint64_t y = rng_next() % m;
            /* Log first 10 random samples on the 64-bit composite modulus M_COMP_64 */
            char cname[32];
            const char *csv_name = NULL;
            if (m == M_COMP_64 && y != 0ULL && logged_u64 < LOG_RAND_U64) {
                logged_u64++;
                snprintf(cname, sizeof(cname), "rand_u64_%04d", logged_u64);
                csv_name = cname;
            }
            u64_total++;
            if (!check_u64_case(y, m, &stats_64, csv, csv_name, &u64_inv, &u64_noninv)) {
                u64_fails++;
            }
        }
    }

    printf("[3] General Odd 64-bit Moduli (k = %d, 2k = %d < 64, prime & composite)\n",
           PORNIN_U64_K, 2 * PORNIN_U64_K);
    printf("    Invalid moduli checks (0, 1, even) : %d/6 PASSED\n", 6 - bad_mod_fails);
    printf("    Odd moduli tested                  : 3, 15, 10^9+7, (10^9+7)(10^9+9), 2^64-59, 2^64-1\n");
    printf("    Total 64-bit cases                 : %" PRIu64 " (invertible=%" PRIu64 ", non-invertible=%" PRIu64 ")\n",
           u64_total, u64_inv, u64_noninv);
    printf("    64-bit correctness summary         : %" PRIu64 "/%" PRIu64 " PASSED (%d failed)\n\n",
           u64_total - (uint64_t)(u64_fails - bad_mod_fails), u64_total, u64_fails);
    total_fails += u64_fails;

    /* -----------------------------------------------------------------------
       4. Appendix A Bit-Length Reduction Proof Summary
       ----------------------------------------------------------------------- */
    printf("[4] Appendix A Proof Verification (len(a)+len(b) drops by >= k - 1 per outer step)\n");
    printf("    Worst-case trace y = 2^254 (p = 2^255 - 19, k = 31, required reduction >= 30):\n");
    printf("    iter | len_a+len_b (before -> after) | reduction | bound_ok\n");
    for (int i = 0; i < PORNIN_25519_OUTER_STEPS; i++) {
        printf("    %4d | %3d + %3d = %3d -> %3d + %3d = %3d | %9d | %s\n",
               worst_steps[i].outer_iter,
               worst_steps[i].len_a_before, worst_steps[i].len_b_before, worst_steps[i].sum_before,
               worst_steps[i].len_a_after,  worst_steps[i].len_b_after,  worst_steps[i].sum_after,
               worst_steps[i].reduction,
               worst_steps[i].bound_ok ? "PASS" : "FAIL");
    }
    printf("\n");
    printf("    255-bit (k=31, min>=30): %" PRIu64 " outer steps (%" PRIu64 " non-term active), "
           "min_reduction=%d, violations=%" PRIu64 "\n",
           stats_255.total_steps, stats_255.nonterm_active_steps,
           stats_255.min_nonterm_reduction, stats_255.violations);
    printf("    64-bit  (k=20, min>=19): %" PRIu64 " outer steps (%" PRIu64 " non-term active), "
           "min_reduction=%d, violations=%" PRIu64 "\n\n",
           stats_64.total_steps, stats_64.nonterm_active_steps,
           stats_64.min_nonterm_reduction, stats_64.violations);

    if (stats_255.violations > 0 || stats_64.violations > 0) {
        total_fails += (int)(stats_255.violations + stats_64.violations);
    }

    fclose(csv);

    printf("===========================================================================\n");
    printf("OVERALL RESULT: %s (%d failures)\n",
           total_fails == 0 ? "ALL TESTS PASSED" : "FAILED", total_fails);
    printf("Deterministic CSV written (LF line endings): pornin_proof_verify.csv\n");
    printf("===========================================================================\n");

    return total_fails != 0;
}
