/* Week 1 - Signed 64-bit Extended Euclidean Algorithm & Practical Applications
   - Implements both iterative and recursive Extended GCD on signed int64_t
   - Verifies Bezout's identity a*x + b*y = gcd(a, b) using __int128 (overflow-safe)
     and cross-checks gcd(|a|, |b|) against euclid64() from gcd.h
   - Practical Application 1: Modular multiplicative inverse (a^-1 mod m),
     including RSA key-generation test cases with e = 65537 + encrypt/decrypt round-trip
   - Practical Application 2: Linear Diophantine equation a*x + b*y = c
   - Runs curated sample tests + 1,000 signed 64-bit stress tests (via inputs.c xorshift64*)
   - Exports results to extended_gcd_results.csv and prints summary to terminal
*/

#include <stdio.h>
#include <stdint.h>
#include <limits.h>
#include <string.h>
#include "gcd.h"
#include "inputs.h"

#define SEED         20261218ULL
#define STRESS_TESTS 1000

typedef struct {
    int64_t g;
    int64_t x;
    int64_t y;
} ExtGcdResult;

typedef struct {
    int solvable;
    int64_t g;
    __int128 x0;
    __int128 y0;
    int64_t dx; /* b / g  */
    int64_t dy; /* -a / g */
} DiophantineSol;

/* Convert signed __int128 to decimal string for safe printing */
static void i128_to_str(__int128 val, char *buf, size_t buf_size)
{
    char tmp[64];
    int pos = 0;
    unsigned __int128 u;
    int neg = 0;

    if (val < 0) {
        neg = 1;
        u = (unsigned __int128)(-(val + 1)) + 1;
    } else {
        u = (unsigned __int128)val;
    }

    if (u == 0) {
        tmp[pos++] = '0';
    } else {
        while (u > 0) {
            tmp[pos++] = (char)('0' + (int)(u % 10));
            u /= 10;
        }
    }
    if (neg) tmp[pos++] = '-';

    size_t out = 0;
    while (pos > 0 && out + 1 < buf_size) {
        buf[out++] = tmp[--pos];
    }
    buf[out] = '\0';
}

/* Safe unsigned magnitude of signed int64_t */
static uint64_t abs_u64(int64_t v)
{
    if (v >= 0) return (uint64_t)v;
    return (uint64_t)(-(v + 1)) + 1ULL;
}

/* Iterative Extended GCD for non-negative int64_t (0 <= a, b <= INT64_MAX) */
static ExtGcdResult ext_gcd_iter_nonneg(int64_t a, int64_t b)
{
    int64_t old_r = a, r = b;
    int64_t old_s = 1, s = 0;
    int64_t old_t = 0, t = 1;

    while (r != 0) {
        int64_t q = old_r / r;
        int64_t next_r = old_r - q * r;
        old_r = r;
        r = next_r;

        if (r == 0) {
            /* Final step: (s, t) are the Bezout coefficients for old_r = g */
            old_s = s;
            old_t = t;
            break;
        }

        int64_t next_s = old_s - q * s;
        old_s = s;
        s = next_s;

        int64_t next_t = old_t - q * t;
        old_t = t;
        t = next_t;
    }

    ExtGcdResult res = { old_r, old_s, old_t };
    return res;
}

/* Signed 64-bit Iterative Extended GCD (valid for |a|, |b| <= INT64_MAX) */
static ExtGcdResult ext_gcd_iter(int64_t a, int64_t b)
{
    int64_t sign_a = (a < 0) ? -1 : 1;
    int64_t sign_b = (b < 0) ? -1 : 1;
    int64_t ua = (a < 0) ? -a : a;
    int64_t ub = (b < 0) ? -b : b;

    ExtGcdResult res = ext_gcd_iter_nonneg(ua, ub);
    res.x *= sign_a;
    res.y *= sign_b;
    return res;
}

/* Recursive Extended GCD for non-negative int64_t (0 <= a, b <= INT64_MAX) */
static ExtGcdResult ext_gcd_rec_nonneg(int64_t a, int64_t b)
{
    if (b == 0) {
        ExtGcdResult base = { a, 1, 0 };
        return base;
    }
    ExtGcdResult sub = ext_gcd_rec_nonneg(b, a % b);
    ExtGcdResult res;
    res.g = sub.g;
    res.x = sub.y;
    res.y = sub.x - (a / b) * sub.y;
    return res;
}

/* Signed 64-bit Recursive Extended GCD (valid for |a|, |b| <= INT64_MAX) */
static ExtGcdResult ext_gcd_rec(int64_t a, int64_t b)
{
    int64_t sign_a = (a < 0) ? -1 : 1;
    int64_t sign_b = (b < 0) ? -1 : 1;
    int64_t ua = (a < 0) ? -a : a;
    int64_t ub = (b < 0) ? -b : b;

    ExtGcdResult res = ext_gcd_rec_nonneg(ua, ub);
    res.x *= sign_a;
    res.y *= sign_b;
    return res;
}

/* Verify Bezout identity a*x + b*y == g in __int128 and gcd(|a|, |b|) == g */
static int verify_bezout(int64_t a, int64_t b, ExtGcdResult r)
{
    if (r.g < 0) return 0;
    __int128 lhs = (__int128)a * (__int128)r.x + (__int128)b * (__int128)r.y;
    if (lhs != (__int128)r.g) return 0;
    uint64_t g_ref = euclid64(abs_u64(a), abs_u64(b));
    if ((uint64_t)r.g != g_ref) return 0;
    return 1;
}

/* Application 1: Modular multiplicative inverse a^-1 mod m (returns 1 if exists) */
static int mod_inverse(int64_t a, int64_t m, int64_t *inv_out, int64_t *gcd_out)
{
    if (m <= 0) {
        if (gcd_out) *gcd_out = 0;
        return 0;
    }
    if (m == 1) {
        if (inv_out) *inv_out = 0;
        if (gcd_out) *gcd_out = 1;
        return 1;
    }

    int64_t a_mod = a % m;
    if (a_mod < 0) a_mod += m;

    ExtGcdResult r = ext_gcd_iter(a_mod, m);
    if (gcd_out) *gcd_out = r.g;
    if (r.g != 1) return 0;

    int64_t inv = r.x % m;
    if (inv < 0) inv += m;
    if (inv_out) *inv_out = inv;
    return 1;
}

/* Modular exponentiation (base^exp mod mod) using unsigned __int128 for RSA verification */
static uint64_t pow_mod_u64(uint64_t base, uint64_t exp, uint64_t mod)
{
    uint64_t res = 1 % mod;
    uint64_t b = base % mod;
    while (exp > 0) {
        if (exp & 1ULL) {
            res = (uint64_t)(((unsigned __int128)res * (unsigned __int128)b) % mod);
        }
        b = (uint64_t)(((unsigned __int128)b * (unsigned __int128)b) % mod);
        exp >>= 1;
    }
    return res;
}

/* Application 2: Solve linear Diophantine equation a*x + b*y = c */
static int solve_diophantine(int64_t a, int64_t b, int64_t c, DiophantineSol *sol)
{
    if (a == 0 && b == 0) {
        sol->g = 0;
        sol->solvable = (c == 0) ? 1 : 0;
        sol->x0 = 0;
        sol->y0 = 0;
        sol->dx = 1;
        sol->dy = 0;
        return sol->solvable;
    }

    ExtGcdResult r = ext_gcd_iter(a, b);
    sol->g = r.g;
    if (c % r.g != 0) {
        sol->solvable = 0;
        sol->x0 = 0;
        sol->y0 = 0;
        sol->dx = 0;
        sol->dy = 0;
        return 0;
    }

    __int128 scale = (__int128)(c / r.g);
    __int128 x0 = (__int128)r.x * scale;
    __int128 y0 = (__int128)r.y * scale;
    int64_t dx = b / r.g;
    int64_t dy = -(a / r.g);

    /* Shift along general family to keep |x0| small */
    if (dx != 0) {
        __int128 k = x0 / (__int128)dx;
        x0 -= k * (__int128)dx;
        y0 -= k * (__int128)dy;
    }

    sol->solvable = 1;
    sol->x0 = x0;
    sol->y0 = y0;
    sol->dx = dx;
    sol->dy = dy;
    return 1;
}

static int verify_diophantine(int64_t a, int64_t b, int64_t c, const DiophantineSol *sol)
{
    if (a == 0 && b == 0) {
        return sol->solvable == (c == 0);
    }
    uint64_t g_ref = euclid64(abs_u64(a), abs_u64(b));
    if ((uint64_t)sol->g != g_ref) return 0;

    int expected_solvable = (c % sol->g == 0) ? 1 : 0;
    if (sol->solvable != expected_solvable) return 0;
    if (!sol->solvable) return 1;

    /* Check particular solution and 4 shifted family solutions in __int128 */
    for (int k = -2; k <= 2; k++) {
        __int128 xk = sol->x0 + (__int128)k * (__int128)sol->dx;
        __int128 yk = sol->y0 + (__int128)k * (__int128)sol->dy;
        __int128 lhs = (__int128)a * xk + (__int128)b * yk;
        if (lhs != (__int128)c) return 0;
    }
    return 1;
}

/* Generate signed 64-bit random value in [-INT64_MAX, INT64_MAX] with varied bit-widths */
static int64_t rand_signed64(void)
{
    int shift = (int)(rng_next() % 63); /* 0..62 -> magnitude uses 1..63 bits */
    uint64_t mag = (rng_next() >> (shift + 1)) & (uint64_t)INT64_MAX;
    if (mag == 0) mag = 1;
    int64_t val = (int64_t)mag;
    if (rng_next() & 1ULL) val = -val;
    return val;
}

int main(void)
{
    FILE *csv = fopen("extended_gcd_results.csv", "w");
    if (!csv) {
        printf("cannot open extended_gcd_results.csv\n");
        return 1;
    }

    fprintf(csv, "category,case_id,a,b,c_or_m,g,x,y,iter_rec_match,bezout_ok,app_status,pass\n");

    int total_fails = 0;

    printf("=======================================================================================\n");
    printf("SIGNED 64-BIT EXTENDED EUCLIDEAN ALGORITHM & APPLICATIONS\n");
    printf("=======================================================================================\n\n");

    /* -------------------------------------------------------------------------
       SECTION 1: Sample Extended GCD tests (iterative vs recursive + __int128)
       ------------------------------------------------------------------------- */
    typedef struct {
        const char *name;
        int64_t a;
        int64_t b;
    } ExtCase;

    ExtCase ext_cases[] = {
        { "pos_48_18",          48,                   18                   },
        { "pos_99_78",          99,                   78                   },
        { "pos_1071_462",       1071,                 462                  },
        { "neg_a_-48_18",       -48,                  18                   },
        { "neg_b_48_-18",       48,                   -18                  },
        { "neg_both_-48_-18",   -48,                  -18                  },
        { "zero_both",          0,                    0                    },
        { "zero_a_42",          0,                    42                   },
        { "zero_b_42",          42,                   0                    },
        { "zero_a_-42",         0,                    -42                  },
        { "zero_b_-42",         -42,                  0                    },
        { "fib32_F47_F46",      (int64_t)fib(47),     (int64_t)fib(46)     },
        { "fib64_F92_F91",      (int64_t)fib(92),     (int64_t)fib(91)     },
        { "fib64_neg_-F92_F91", -(int64_t)fib(92),    (int64_t)fib(91)     },
        { "max_1_INT64MAX",     1,                    INT64_MAX            },
        { "max_consec",         INT64_MAX,            INT64_MAX - 1        },
        { "max_opposite",       INT64_MAX,            -INT64_MAX           }
    };
    int n_ext = (int)(sizeof(ext_cases) / sizeof(ext_cases[0]));
    int ext_fails = 0;

    printf("[1] Sample Extended GCD (int64_t iterative vs recursive, Bezout verified in __int128)\n");
    printf("%-20s %20s %20s %20s %6s\n", "case", "a", "b", "gcd", "status");

    for (int i = 0; i < n_ext; i++) {
        int64_t a = ext_cases[i].a;
        int64_t b = ext_cases[i].b;
        ExtGcdResult ri = ext_gcd_iter(a, b);
        ExtGcdResult rr = ext_gcd_rec(a, b);

        int match = (ri.g == rr.g && ri.x == rr.x && ri.y == rr.y);
        int bez_ok = verify_bezout(a, b, ri) && verify_bezout(a, b, rr);
        int ok = match && bez_ok;
        if (!ok) ext_fails++;

        fprintf(csv, "sample_extgcd,%s,%lld,%lld,0,%lld,%lld,%lld,%d,%d,OK,%s\n",
                ext_cases[i].name,
                (long long)a, (long long)b,
                (long long)ri.g, (long long)ri.x, (long long)ri.y,
                match, bez_ok, ok ? "PASS" : "FAIL");

        printf("%-20s %20lld %20lld %20lld %6s\n",
               ext_cases[i].name, (long long)a, (long long)b, (long long)ri.g,
               ok ? "PASS" : "FAIL");
    }
    printf("Section 1 summary: %d/%d PASSED\n\n", n_ext - ext_fails, n_ext);
    total_fails += ext_fails;

    /* -------------------------------------------------------------------------
       SECTION 2: Application 1 - Modular Multiplicative Inverse (incl. RSA e=65537)
       ------------------------------------------------------------------------- */
    typedef struct {
        const char *name;
        int64_t a;
        int64_t m;
        int expect_exists;
        int64_t rsa_p; /* non-zero if RSA round-trip test applies */
        int64_t rsa_q;
    } ModInvCase;

    ModInvCase mod_cases[] = {
        { "small_3_mod_11",           3,      11,                  1, 0,          0          },
        { "neg_-3_mod_11",            -3,     11,                  1, 0,          0          },
        { "no_inv_6_mod_15",          6,      15,                  0, 0,          0          },
        { "rsa_small_e17",            17,     60LL * 52LL,         1, 61,         53         },
        { "rsa_med_e65537",           65537,  10006LL * 10008LL,   1, 10007,      10009      },
        { "rsa_64bit_e65537",         65537,  2147483646LL * 1000000006LL, 1, 2147483647LL, 1000000007LL },
        { "prime_mod_e65537",         65537,  1000000007LL,        1, 0,          0          },
        { "rsa_bad_e_divides_phi",    65537,  65537LL * 12345LL,   0, 0,          0          }
    };
    int n_mod = (int)(sizeof(mod_cases) / sizeof(mod_cases[0]));
    int mod_fails = 0;

    printf("[2] Application 1: Modular Inverse (a^-1 mod m, including RSA e = 65537)\n");
    printf("%-24s %10s %20s %20s %10s %6s\n", "case", "a", "m", "a^-1 mod m", "rsa_check", "status");

    for (int i = 0; i < n_mod; i++) {
        int64_t a = mod_cases[i].a;
        int64_t m = mod_cases[i].m;
        int64_t inv = 0, g = 0;
        int exists = mod_inverse(a, m, &inv, &g);

        int ok = (exists == mod_cases[i].expect_exists);
        int bez_ok = 1;
        const char *rsa_str = "-";

        if (exists) {
            int64_t a_mod = a % m;
            if (a_mod < 0) a_mod += m;
            __int128 prod_mod = ((__int128)a_mod * (__int128)inv) % (__int128)m;
            if (inv < 0 || inv >= m || prod_mod != 1) {
                bez_ok = 0;
                ok = 0;
            }
            if (mod_cases[i].rsa_p > 0 && mod_cases[i].rsa_q > 0) {
                uint64_t n_rsa = (uint64_t)mod_cases[i].rsa_p * (uint64_t)mod_cases[i].rsa_q;
                uint64_t msg = 2511002022ULL % (n_rsa - 2) + 2;
                uint64_t cipher = pow_mod_u64(msg, (uint64_t)a, n_rsa);
                uint64_t plain  = pow_mod_u64(cipher, (uint64_t)inv, n_rsa);
                if (plain == msg) {
                    rsa_str = "ENC/DEC OK";
                } else {
                    rsa_str = "RSA FAIL";
                    ok = 0;
                }
            }
        }
        if (!ok) mod_fails++;

        fprintf(csv, "sample_modinv,%s,%lld,0,%lld,%lld,%lld,0,1,%d,%s,%s\n",
                mod_cases[i].name, (long long)a, (long long)m,
                (long long)g, (long long)(exists ? inv : 0),
                bez_ok, exists ? "INV_FOUND" : "NO_INV", ok ? "PASS" : "FAIL");

        if (exists) {
            printf("%-24s %10lld %20lld %20lld %10s %6s\n",
                   mod_cases[i].name, (long long)a, (long long)m, (long long)inv,
                   rsa_str, ok ? "PASS" : "FAIL");
        } else {
            printf("%-24s %10lld %20lld %20s %10s %6s\n",
                   mod_cases[i].name, (long long)a, (long long)m, "NO INVERSE",
                   rsa_str, ok ? "PASS" : "FAIL");
        }
    }
    printf("Section 2 summary: %d/%d PASSED\n\n", n_mod - mod_fails, n_mod);
    total_fails += mod_fails;

    /* -------------------------------------------------------------------------
       SECTION 3: Application 2 - Linear Diophantine Equation a*x + b*y = c
       ------------------------------------------------------------------------- */
    typedef struct {
        const char *name;
        int64_t a;
        int64_t b;
        int64_t c;
        int expect_solvable;
    } DioCase;

    DioCase dio_cases[] = {
        { "basic_solvable",      48,                18,                12,        1 },
        { "basic_unsolvable",    48,                18,                10,        0 },
        { "neg_coeff",           -35,               15,                25,        1 },
        { "neg_rhs",             99,                78,                -9,        1 },
        { "fib64_diophantine",   (int64_t)fib(92),  (int64_t)fib(91),  123456789, 1 },
        { "zero_a_solvable",     0,                 14,                28,        1 },
        { "zero_a_unsolvable",   0,                 14,                15,        0 },
        { "degenerate_0_0_0",    0,                 0,                 0,         1 },
        { "degenerate_0_0_5",    0,                 0,                 5,         0 }
    };
    int n_dio = (int)(sizeof(dio_cases) / sizeof(dio_cases[0]));
    int dio_fails = 0;

    printf("[3] Application 2: Linear Diophantine Equation (a*x + b*y = c)\n");
    printf("%-20s %20s %20s %12s %12s %6s\n", "case", "a", "b", "c", "result", "status");

    for (int i = 0; i < n_dio; i++) {
        int64_t a = dio_cases[i].a;
        int64_t b = dio_cases[i].b;
        int64_t c = dio_cases[i].c;
        DiophantineSol sol;
        int solvable = solve_diophantine(a, b, c, &sol);
        int ver = verify_diophantine(a, b, c, &sol);
        int ok = (solvable == dio_cases[i].expect_solvable) && ver;
        if (!ok) dio_fails++;

        char xbuf[64], ybuf[64];
        i128_to_str(sol.x0, xbuf, sizeof(xbuf));
        i128_to_str(sol.y0, ybuf, sizeof(ybuf));

        fprintf(csv, "sample_diophantine,%s,%lld,%lld,%lld,%lld,%s,%s,1,%d,%s,%s\n",
                dio_cases[i].name, (long long)a, (long long)b, (long long)c,
                (long long)sol.g, solvable ? xbuf : "0", solvable ? ybuf : "0",
                ver, solvable ? "SOLVED" : "NO_SOLUTION", ok ? "PASS" : "FAIL");

        printf("%-20s %20lld %20lld %12lld %12s %6s\n",
               dio_cases[i].name, (long long)a, (long long)b, (long long)c,
               solvable ? "SOLVED" : "NO_SOLUTION", ok ? "PASS" : "FAIL");
    }
    printf("Section 3 summary: %d/%d PASSED\n\n", n_dio - dio_fails, n_dio);
    total_fails += dio_fails;

    /* -------------------------------------------------------------------------
       SECTION 4: 1,000 signed 64-bit stress tests (ExtGCD + ModInv + Diophantine)
       ------------------------------------------------------------------------- */
    rng_seed(SEED);
    int stress_fails = 0;
    int stress_modinv_found = 0;
    int stress_dio_solved = 0;

    for (int i = 0; i < STRESS_TESTS; i++) {
        int64_t a = rand_signed64();
        int64_t b = rand_signed64();

        ExtGcdResult ri = ext_gcd_iter(a, b);
        ExtGcdResult rr = ext_gcd_rec(a, b);
        int match = (ri.g == rr.g && ri.x == rr.x && ri.y == rr.y);
        int bez_ok = verify_bezout(a, b, ri) && verify_bezout(a, b, rr);

        /* Stress check modular inverse with m = |b| (if m >= 2) */
        int64_t m = (b < 0) ? -b : b;
        int mod_ok = 1;
        if (m >= 2) {
            int64_t inv = 0, mg = 0;
            int ex = mod_inverse(a, m, &inv, &mg);
            if (ex) {
                stress_modinv_found++;
                int64_t a_mod = a % m;
                if (a_mod < 0) a_mod += m;
                if (mg != 1 || inv < 0 || inv >= m ||
                    (((__int128)a_mod * (__int128)inv) % (__int128)m) != 1) {
                    mod_ok = 0;
                }
            } else {
                if (mg == 1) mod_ok = 0;
            }
        }

        /* Stress check Diophantine equation */
        int64_t c;
        if (i % 2 == 0) {
            /* Solvable instance: c = k * g, keep |c| within INT64_MAX */
            int64_t max_k = (ri.g > 0) ? (INT64_MAX / ri.g) : 1;
            if (max_k > 1000) max_k = 1000;
            int64_t k = (int64_t)(rng_next() % (uint64_t)(2 * max_k + 1)) - max_k;
            c = k * ri.g;
        } else {
            /* Random c (may or may not be divisible by g) */
            c = rand_signed64();
        }
        DiophantineSol sol;
        int dio_solv = solve_diophantine(a, b, c, &sol);
        if (dio_solv) stress_dio_solved++;
        int dio_ok = verify_diophantine(a, b, c, &sol);

        int ok = match && bez_ok && mod_ok && dio_ok;
        if (!ok) stress_fails++;

        char cid[32];
        snprintf(cid, sizeof(cid), "stress_%04d", i + 1);
        fprintf(csv, "stress64,%s,%lld,%lld,%lld,%lld,%lld,%lld,%d,%d,%s,%s\n",
                cid, (long long)a, (long long)b, (long long)c,
                (long long)ri.g, (long long)ri.x, (long long)ri.y,
                match, bez_ok, dio_solv ? "SOLVED" : "NO_SOLUTION",
                ok ? "PASS" : "FAIL");
    }

    printf("[4] 64-bit Signed Stress Tests (%d random pairs, seed=%llu)\n",
           STRESS_TESTS, (unsigned long long)SEED);
    printf("    Iter == Rec & Bezout (__int128) & ModInv & Diophantine : %d/%d PASSED\n",
           STRESS_TESTS - stress_fails, STRESS_TESTS);
    printf("    Coprime mod-inverse found : %d/%d | Diophantine solvable : %d/%d\n\n",
           stress_modinv_found, STRESS_TESTS, stress_dio_solved, STRESS_TESTS);
    total_fails += stress_fails;

    fclose(csv);

    printf("Overall Extended GCD suite: %s (%d failures)\n",
           total_fails == 0 ? "ALL TESTS PASSED" : "FAILED", total_fails);
    printf("CSV written: extended_gcd_results.csv\n");

    return total_fails != 0;
}
