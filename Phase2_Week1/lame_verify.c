/* Week 1 - Lame's Theorem verification
   - Consecutive Fibonacci pairs (F_{n+1}, F_n) for 32-bit (n = 2..46) and 64-bit (n = 2..92)
   - Compares actual Euclid division steps against 3 theoretical upper bounds:
       1) Lame decimal bound:  5 * d                 (d = decimal digits of b)
       2) Golden-ratio bound:  floor(log_phi(b)) + 1 (phi = (1 + sqrt(5)) / 2)
       3) Bit-length bound:    2 * floor(log2(b)) + 1 (= 2 * bit_len(b) - 1 <= 2 * bit_len(b))
   - Exhaustive check over all 1 <= b <= a <= 2000 (2,001,000 pairs)
   - Random check over 100,000 pairs (32-bit and 64-bit, generated via inputs.c xorshift64*)
   - Exports detailed results to lame_verify.csv and prints summary to terminal
*/

#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include "gcd.h"
#include "inputs.h"

#define SEED         20261218ULL
#define EXHAUST_MAX  2000
#define RANDOM_PAIRS 100000

static int euclid_steps32(uint32_t a, uint32_t b, uint32_t *gcd_out)
{
    int steps = 0;
    while (b != 0) {
        uint32_t r = a % b;
        a = b;
        b = r;
        steps++;
    }
    if (gcd_out) *gcd_out = a;
    return steps;
}

static int euclid_steps64(uint64_t a, uint64_t b, uint64_t *gcd_out)
{
    int steps = 0;
    while (b != 0) {
        uint64_t r = a % b;
        a = b;
        b = r;
        steps++;
    }
    if (gcd_out) *gcd_out = a;
    return steps;
}

static int dec_digits(uint64_t b)
{
    if (b == 0) return 1;
    int d = 0;
    while (b > 0) {
        d++;
        b /= 10;
    }
    return d;
}

static int bit_length(uint64_t b)
{
    if (b == 0) return 1;
    int bits = 0;
    while (b > 0) {
        bits++;
        b >>= 1;
    }
    return bits;
}

static int bound_log_phi(uint64_t b)
{
    static long double inv_ln_phi = 0.0L;
    if (inv_ln_phi == 0.0L) {
        long double phi = (1.0L + sqrtl(5.0L)) / 2.0L;
        inv_ln_phi = 1.0L / logl(phi);
    }
    if (b <= 1) return 1;
    return (int)floorl(logl((long double)b) * inv_ln_phi) + 1;
}

static int bound_5d(uint64_t b)
{
    return 5 * dec_digits(b);
}

/* From halving every 2 steps: steps(a, b) <= 2 * floor(log2(b)) + 1 = 2 * bit_len(b) - 1 */
static int bound_bits(uint64_t b)
{
    return 2 * bit_length(b) - 1;
}

static void write_csv_row(FILE *csv, const char *mode, int n,
                          uint64_t a, uint64_t b, uint64_t g, int steps)
{
    int d = dec_digits(b);
    int blen = bit_length(b);
    int b5d = 5 * d;
    int bphi = bound_log_phi(b);
    int bbits = 2 * blen - 1;

    fprintf(csv, "%s,%d,%llu,%llu,%llu,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
            mode, n,
            (unsigned long long)a, (unsigned long long)b, (unsigned long long)g,
            steps, d, blen, b5d, bphi, bbits,
            steps <= b5d ? 1 : 0,
            steps <= bphi ? 1 : 0,
            steps <= bbits ? 1 : 0);
}

static uint64_t rand_nonzero_bits(int bits)
{
    uint64_t x = rng_next() >> (64 - bits);
    return x ? x : 1;
}

int main(void)
{
    FILE *csv = fopen("lame_verify.csv", "w");
    if (!csv) {
        printf("cannot open lame_verify.csv\n");
        return 1;
    }

    fprintf(csv,
            "mode,n,a,b,gcd,steps,dec_digits_b,bit_len_b,"
            "bound_5d,bound_log_phi,bound_bits,pass_5d,pass_log_phi,pass_bits\n");

    int total_fails = 0;

    printf("=========================================================================\n");
    printf("LAME'S THEOREM VERIFICATION (32-bit & 64-bit)\n");
    printf("=========================================================================\n\n");

    /* 1. Consecutive Fibonacci pairs: 32-bit (n = 2..46) */
    int fib32_viol_5d = 0, fib32_viol_phi = 0, fib32_viol_bits = 0;
    int fib32_exact_phi = 0, fib32_gcd_err = 0, fib32_step_err = 0;
    int fib32_max_steps = 0;

    printf("[1] Consecutive Fibonacci 32-bit: (F_{n+1}, F_n), n = 2..46\n");
    printf("%-4s %-12s %-12s %5s %4s %4s %5s %7s %6s %6s\n",
           "n", "F_{n+1}", "F_n", "steps", "d", "bits", "5*d", "log_phi", "2b-1", "status");

    for (int n = 2; n <= 46; n++) {
        uint64_t a64 = fib(n + 1);
        uint64_t b64 = fib(n);
        uint32_t a = (uint32_t)a64;
        uint32_t b = (uint32_t)b64;
        uint32_t g = 0;
        int steps = euclid_steps32(a, b, &g);

        int d = dec_digits(b);
        int blen = bit_length(b);
        int b5d = bound_5d(b);
        int bphi = bound_log_phi(b);
        int bbits = bound_bits(b);

        if (a64 > UINT32_MAX || b64 > UINT32_MAX || g != 1 || g != euclid32(a, b))
            fib32_gcd_err++;
        if (steps != n - 1) fib32_step_err++;
        if (steps > b5d) fib32_viol_5d++;
        if (steps > bphi) fib32_viol_phi++;
        if (steps > bbits) fib32_viol_bits++;
        if (steps == bphi) fib32_exact_phi++;
        if (steps > fib32_max_steps) fib32_max_steps = steps;

        write_csv_row(csv, "fib32", n, a, b, g, steps);

        if (n <= 6 || n == 20 || n == 30 || n == 40 || n >= 44) {
            int ok = (steps <= b5d && steps <= bphi && steps <= bbits && g == 1);
            printf("%-4d %-12u %-12u %5d %4d %4d %5d %7d %6d %6s\n",
                   n, a, b, steps, d, blen, b5d, bphi, bbits, ok ? "PASS" : "FAIL");
        }
    }
    printf("Summary fib32 (45 pairs): max_steps=%d, exact_log_phi=%d/45, "
           "violations(5d/phi/bits)=%d/%d/%d, gcd_err=%d, step_err=%d\n\n",
           fib32_max_steps, fib32_exact_phi,
           fib32_viol_5d, fib32_viol_phi, fib32_viol_bits,
           fib32_gcd_err, fib32_step_err);
    total_fails += fib32_viol_5d + fib32_viol_phi + fib32_viol_bits + fib32_gcd_err + fib32_step_err;

    /* 2. Consecutive Fibonacci pairs: 64-bit (n = 2..92) */
    int fib64_viol_5d = 0, fib64_viol_phi = 0, fib64_viol_bits = 0;
    int fib64_exact_phi = 0, fib64_gcd_err = 0, fib64_step_err = 0;
    int fib64_max_steps = 0;

    printf("[2] Consecutive Fibonacci 64-bit: (F_{n+1}, F_n), n = 2..92\n");
    printf("%-4s %-20s %-20s %5s %4s %4s %5s %7s %6s %6s\n",
           "n", "F_{n+1}", "F_n", "steps", "d", "bits", "5*d", "log_phi", "2b-1", "status");

    for (int n = 2; n <= 92; n++) {
        uint64_t a = fib(n + 1);
        uint64_t b = fib(n);
        uint64_t g = 0;
        int steps = euclid_steps64(a, b, &g);

        int d = dec_digits(b);
        int blen = bit_length(b);
        int b5d = bound_5d(b);
        int bphi = bound_log_phi(b);
        int bbits = bound_bits(b);

        if (g != 1 || g != euclid64(a, b)) fib64_gcd_err++;
        if (steps != n - 1) fib64_step_err++;
        if (steps > b5d) fib64_viol_5d++;
        if (steps > bphi) fib64_viol_phi++;
        if (steps > bbits) fib64_viol_bits++;
        if (steps == bphi) fib64_exact_phi++;
        if (steps > fib64_max_steps) fib64_max_steps = steps;

        write_csv_row(csv, "fib64", n, a, b, g, steps);

        if (n <= 5 || n == 46 || n == 60 || n == 75 || n >= 90) {
            int ok = (steps <= b5d && steps <= bphi && steps <= bbits && g == 1);
            printf("%-4d %-20llu %-20llu %5d %4d %4d %5d %7d %6d %6s\n",
                   n, (unsigned long long)a, (unsigned long long)b,
                   steps, d, blen, b5d, bphi, bbits, ok ? "PASS" : "FAIL");
        }
    }
    printf("Summary fib64 (91 pairs): max_steps=%d, exact_log_phi=%d/91, "
           "violations(5d/phi/bits)=%d/%d/%d, gcd_err=%d, step_err=%d\n\n",
           fib64_max_steps, fib64_exact_phi,
           fib64_viol_5d, fib64_viol_phi, fib64_viol_bits,
           fib64_gcd_err, fib64_step_err);
    total_fails += fib64_viol_5d + fib64_viol_phi + fib64_viol_bits + fib64_gcd_err + fib64_step_err;

    /* 3. Exhaustive check: 1 <= b <= a <= 2000 */
    uint64_t ex_pairs = 0;
    uint64_t ex_total_steps = 0;
    int ex_viol_5d = 0, ex_viol_phi = 0, ex_viol_bits = 0;
    int ex_max_steps = 0;
    uint32_t ex_worst_a = 1, ex_worst_b = 1, ex_worst_g = 1;

    for (uint32_t a = 1; a <= EXHAUST_MAX; a++) {
        for (uint32_t b = 1; b <= a; b++) {
            uint32_t g = 0;
            int steps = euclid_steps32(a, b, &g);
            int b5d = bound_5d(b);
            int bphi = bound_log_phi(b);
            int bbits = bound_bits(b);

            if (steps > b5d) ex_viol_5d++;
            if (steps > bphi) ex_viol_phi++;
            if (steps > bbits) ex_viol_bits++;

            if (steps > ex_max_steps) {
                ex_max_steps = steps;
                ex_worst_a = a;
                ex_worst_b = b;
                ex_worst_g = g;
            }
            ex_total_steps += (uint64_t)steps;
            ex_pairs++;
        }
    }

    write_csv_row(csv, "exhaustive_worst", 0, ex_worst_a, ex_worst_b, ex_worst_g, ex_max_steps);

    printf("[3] Exhaustive check: 1 <= b <= a <= %d\n", EXHAUST_MAX);
    printf("    Pairs checked : %llu\n", (unsigned long long)ex_pairs);
    printf("    Avg steps     : %.3f\n", (double)ex_total_steps / (double)ex_pairs);
    printf("    Worst pair    : (%u, %u), gcd=%u, steps=%d (bounds: 5d=%d, log_phi=%d, 2b-1=%d)\n",
           ex_worst_a, ex_worst_b, ex_worst_g, ex_max_steps,
           bound_5d(ex_worst_b), bound_log_phi(ex_worst_b), bound_bits(ex_worst_b));
    printf("    Violations    : 5*d=%d, log_phi=%d, 2*bits-1=%d  -> %s\n\n",
           ex_viol_5d, ex_viol_phi, ex_viol_bits,
           (ex_viol_5d + ex_viol_phi + ex_viol_bits == 0) ? "PASS" : "FAIL");
    total_fails += ex_viol_5d + ex_viol_phi + ex_viol_bits;

    /* 4. Random check: 100,000 pairs (normalized a >= b >= 1) for both 32-bit and 64-bit */
    int widths[2] = { 32, 64 };
    const char *rmodes[2] = { "random32_worst", "random64_worst" };

    printf("[4] Random check: %d pairs per bit-width (xorshift64*, seed=%llu, normalized a >= b >= 1)\n",
           RANDOM_PAIRS, (unsigned long long)SEED);

    for (int w = 0; w < 2; w++) {
        int bits = widths[w];
        rng_seed(SEED + (uint64_t)bits);

        int viol_5d = 0, viol_phi = 0, viol_bits = 0, gcd_err = 0;
        int max_steps = 0;
        uint64_t total_steps = 0;
        uint64_t worst_a = 1, worst_b = 1, worst_g = 1;
        double max_ratio_phi = 0.0;

        for (int i = 0; i < RANDOM_PAIRS; i++) {
            uint64_t a = rand_nonzero_bits(bits);
            uint64_t b = rand_nonzero_bits(bits);
            if (a < b) {
                uint64_t t = a;
                a = b;
                b = t;
            }

            uint64_t g = 0;
            int steps = euclid_steps64(a, b, &g);
            if (g != euclid64(a, b)) gcd_err++;

            int b5d = bound_5d(b);
            int bphi = bound_log_phi(b);
            int bbits = bound_bits(b);

            if (steps > b5d) viol_5d++;
            if (steps > bphi) viol_phi++;
            if (steps > bbits) viol_bits++;

            double ratio = (double)steps / (double)bphi;
            if (ratio > max_ratio_phi) max_ratio_phi = ratio;

            if (steps > max_steps) {
                max_steps = steps;
                worst_a = a;
                worst_b = b;
                worst_g = g;
            }
            total_steps += (uint64_t)steps;
        }

        write_csv_row(csv, rmodes[w], 0, worst_a, worst_b, worst_g, max_steps);

        int ok = (viol_5d + viol_phi + viol_bits + gcd_err == 0);
        printf("    %d-bit: avg_steps=%.3f, max_steps=%d, max(steps/log_phi)=%.4f\n",
               bits, (double)total_steps / (double)RANDOM_PAIRS, max_steps, max_ratio_phi);
        printf("            worst=(%llu, %llu), bounds(5d=%d, log_phi=%d, 2b-1=%d), "
               "violations=%d/%d/%d, gcd_err=%d -> %s\n",
               (unsigned long long)worst_a, (unsigned long long)worst_b,
               bound_5d(worst_b), bound_log_phi(worst_b), bound_bits(worst_b),
               viol_5d, viol_phi, viol_bits, gcd_err, ok ? "PASS" : "FAIL");
        total_fails += viol_5d + viol_phi + viol_bits + gcd_err;
    }

    fclose(csv);

    printf("\nOverall Lame verification: %s (%d failures)\n",
           total_fails == 0 ? "ALL CHECKS PASSED" : "FAILED", total_fails);
    printf("CSV written: lame_verify.csv\n");

    return total_fails != 0;
}
