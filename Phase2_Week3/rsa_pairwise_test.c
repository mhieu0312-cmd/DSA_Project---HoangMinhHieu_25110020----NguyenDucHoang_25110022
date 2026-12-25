/* Test cho rsa_dataset.c va pairwise_gcd.c (phan cua Hieu).
   build: gcc -std=c11 -O3 -Wall -Wextra -o rsa_pairwise_test rsa_pairwise_test.c rsa_dataset.c pairwise_gcd.c
   chay : ./rsa_pairwise_test      (tra ve 0 neu dung het) */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rsa_dataset.h"
#include "pairwise_gcd.h"

#define SEED 20261225ULL

static int n_pass = 0, n_fail = 0;

static void check(int ok, const char *what)
{
    if (ok) n_pass++;
    else { n_fail++; printf("  SAI: %s\n", what); }
}

static void *xmalloc(size_t size)
{
    void *p = malloc(size);
    if (p == NULL) { printf("het bo nho\n"); exit(1); }
    return p;
}

static void test_prime(void)
{
    enum { LIMIT = 1000000 };
    unsigned char *comp = xmalloc(LIMIT);
    memset(comp, 0, LIMIT);
    int bad = 0, count = 0;
    for (uint32_t i = 2; i < LIMIT; i++) {
        if (!comp[i])
            for (uint64_t j = (uint64_t)i * i; j < LIMIT; j += i) comp[j] = 1;
        bad += rsa_is_prime_u32(i) != !comp[i];
        count += rsa_is_prime_u32(i);
    }
    free(comp);
    check(bad == 0, "so nguyen to duoi 1 trieu phai khop sang Eratosthenes");
    check(count == 78498, "co dung 78498 so nguyen to duoi 1 trieu");
    check(!rsa_is_prime_u32(0) && !rsa_is_prime_u32(1), "0 va 1 khong phai so nguyen to");
    /* hop so de danh lua Miller-Rabin neu dung thieu co so */
    check(!rsa_is_prime_u32(3215031751u), "3215031751 la hop so");
    check(rsa_is_prime_u32(4294967291u), "4294967291 la so nguyen to 32-bit lon nhat");
    check(!rsa_is_prime_u32(4294967295u), "2^32 - 1 la hop so");
}

static int cmp_u32(const void *x, const void *y)
{
    uint32_t a = *(const uint32_t *)x, b = *(const uint32_t *)y;
    return (a > b) - (a < b);
}

static size_t count_in(const uint32_t *sorted, size_t n, uint32_t v)
{
    size_t lo = 0, hi = n, c = 0;
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        if (sorted[mid] < v) lo = mid + 1; else hi = mid;
    }
    while (lo < n && sorted[lo] == v) { lo++; c++; }
    return c;
}

/* Tinh lai dap an tu p, q that (khong dung nhan is_weak), roi doi chieu voi nhan.
   want[i]: 0 neu an toan, thua so dung chung, hoac N neu bi trung. */
static size_t check_dataset(const rsa_dataset_t *ds, uint64_t *want)
{
    size_t n = ds->n_keys, weak = 0, dup = 0;
    int bad_key = 0, bad_label = 0;
    uint32_t *all = xmalloc(2 * n * sizeof *all);
    memcpy(all, ds->true_p, n * sizeof *all);
    memcpy(all + n, ds->true_q, n * sizeof *all);
    qsort(all, 2 * n, sizeof *all, cmp_u32);

    for (size_t i = 0; i < n; i++) {
        uint32_t p = ds->true_p[i], q = ds->true_q[i];
        bad_key += !rsa_is_prime_u32(p) || !rsa_is_prime_u32(q) || p == q
                || ds->moduli[i] != (uint64_t)p * q || (ds->moduli[i] >> 63) == 0;
        int sp = count_in(all, 2 * n, p) > 1, sq = count_in(all, 2 * n, q) > 1;
        want[i] = sp && sq ? ds->moduli[i] : sp ? p : sq ? q : 0;
        dup += sp && sq;
        weak += want[i] > 0;
        bad_label += ds->is_weak[i] != (want[i] > 0);
    }
    free(all);
    check(bad_key == 0, "N = p*q, p va q nguyen to khac nhau, N du 64 bit");
    check(bad_label == 0, "nhan is_weak khop voi p, q that");
    check(weak == ds->n_weak_true, "n_weak_true khop voi p, q that");
    check(dup == (ds->n_weak_true >= 4 ? 2u : 0u), "co dung 2 khoa trung khi du 4 khoa yeu");
    return weak;
}

static void test_dataset_and_pairwise(size_t n, double ratio, int run_pairwise)
{
    rsa_dataset_t ds;
    if (rsa_dataset_generate(&ds, n, SEED + n, ratio) != 0) {
        check(0, "sinh duoc bo khoa");
        return;
    }
    uint64_t *want = xmalloc(n * sizeof *want), *got = xmalloc(n * sizeof *got);
    size_t weak = check_dataset(&ds, want);

    if (run_pairwise) {
        check(pairwise_gcd_euclid(ds.moduli, n, got) == weak, "euclid dem dung so khoa yeu");
        check(memcmp(got, want, n * sizeof *got) == 0, "euclid ra dung thua so");
        check(pairwise_gcd_branchless(ds.moduli, n, got) == weak, "branchless dem dung so khoa yeu");
        check(memcmp(got, want, n * sizeof *got) == 0, "branchless ra dung thua so");
    }

    int bad = 0;
    for (size_t i = 0; i < n; i++) {
        uint64_t N = ds.moduli[i], d = 0;
        uint64_t phi = (uint64_t)(ds.true_p[i] - 1) * (ds.true_q[i] - 1);
        int ok = rsa_recover_and_verify(N, RSA_PUBLIC_E, want[i], &d, 123456789 + i);
        int can = want[i] > 0 && want[i] < N;
        bad += ok != can;
        if (ok) bad += (uint64_t)((__uint128_t)d * RSA_PUBLIC_E % phi) != 1;
    }
    check(bad == 0, "khoi phuc dung d cho khoa yeu, tu choi khoa an toan va khoa trung");
    printf("  n = %6zu, yeu %5zu: xong%s\n", n, weak, run_pairwise ? "" : " (chi kiem tra bo khoa)");
    free(want);
    free(got);
    rsa_dataset_free(&ds);
}

static void test_deterministic(void)
{
    rsa_dataset_t a, b, c;
    int ok = rsa_dataset_generate(&a, 500, SEED, 0.1) == 0;
    ok = rsa_dataset_generate(&b, 500, SEED, 0.1) == 0 && ok;
    ok = rsa_dataset_generate(&c, 500, SEED + 1, 0.1) == 0 && ok;
    check(ok, "sinh duoc 3 bo khoa");
    if (ok) {
        check(memcmp(a.moduli, b.moduli, 500 * sizeof *a.moduli) == 0, "cung seed ra cung bo khoa");
        check(memcmp(a.moduli, c.moduli, 500 * sizeof *a.moduli) != 0, "khac seed ra bo khoa khac");
    }
    rsa_dataset_free(&a);
    rsa_dataset_free(&b);
    rsa_dataset_free(&c);
}

static void test_edge(void)
{
    rsa_dataset_t ds;
    check(rsa_dataset_generate(&ds, 0, 1, 0.1) == -1, "0 khoa phai bao loi");
    check(rsa_dataset_generate(&ds, 10, 1, -0.1) == -1, "weak_ratio am phai bao loi");
    check(rsa_dataset_generate(&ds, 10, 1, 1.5) == -1, "weak_ratio > 1 phai bao loi");
    check(rsa_dataset_generate(&ds, 10, 0, 0.5) == 0, "seed 0 van chay duoc");
    rsa_dataset_free(&ds);

    /* tinh tay: 77 = 7*11, 91 = 7*13, 221 = 13*17, 437 = 19*23 */
    const uint64_t safe[] = { 77, 221, 437 }, pair[] = { 77, 91, 437 }, dup[] = { 77, 437, 77 };
    uint64_t f[3];
    check(pairwise_gcd_euclid(safe, 3, f) == 0 && !f[0] && !f[1] && !f[2], "3 khoa an toan");
    check(pairwise_gcd_euclid(pair, 3, f) == 2 && f[0] == 7 && f[1] == 7 && !f[2], "77 va 91 lo thua so 7");
    check(pairwise_gcd_branchless(dup, 3, f) == 2 && f[0] == 77 && !f[1] && f[2] == 77, "khoa trung tra ve N");
    /* 77 vua bi trung vua dung chung 7 voi 91: phai giu N = 77, khong bi 7 ghi de */
    const uint64_t both[] = { 77, 77, 91 };
    check(pairwise_gcd_euclid(both, 3, f) == 3 && f[0] == 77 && f[1] == 77 && f[2] == 7, "euclid uu tien khoa trung");
    check(pairwise_gcd_branchless(both, 3, f) == 3 && f[0] == 77 && f[1] == 77 && f[2] == 7, "branchless uu tien khoa trung");
    check(pairwise_gcd_euclid(safe, 1, f) == 0, "1 khoa thi khong co cap nao");

    /* vi du quen thuoc: N = 61*53 = 3233, e = 17, d = 2753 */
    uint64_t d = 0;
    check(rsa_recover_and_verify(3233, 17, 61, &d, 65) == 1 && d == 2753, "N = 3233 ra d = 2753");
    check(rsa_recover_and_verify(3233, 17, 53, NULL, 65) == 1, "dung thua so con lai, d_out NULL");
    check(rsa_recover_and_verify(3233, 17, 3233, &d, 65) == 0, "khoa trung thi khong khoi phuc duoc");
    check(rsa_recover_and_verify(3233, 17, 0, &d, 65) == 0, "thua so 0");
    check(rsa_recover_and_verify(3233, 17, 1, &d, 65) == 0, "thua so 1");
    check(rsa_recover_and_verify(3233, 17, 7, &d, 65) == 0, "7 khong chia het 3233");
    check(rsa_recover_and_verify(3233, 2, 61, &d, 65) == 0, "e chan thi khong co nghich dao");
}

int main(void)
{
    printf("so nguyen to\n");
    test_prime();
    printf("ca bien va vi du tinh tay\n");
    test_edge();
    printf("cung seed, khac seed\n");
    test_deterministic();

    printf("bo khoa, pairwise GCD, khoi phuc khoa\n");
    for (size_t n = 1; n <= 12; n++)
        for (int r = 0; r <= 10; r++) {
            rsa_dataset_t ds;
            uint64_t want[12], got[12];
            if (rsa_dataset_generate(&ds, n, SEED + r, r / 10.0) != 0) { check(0, "sinh bo khoa nho"); continue; }
            size_t weak = check_dataset(&ds, want);
            check(pairwise_gcd_branchless(ds.moduli, n, got) == weak
                  && memcmp(got, want, n * sizeof *got) == 0, "bo khoa nho");
            rsa_dataset_free(&ds);
        }
    test_dataset_and_pairwise(256, 0.05, 1);
    test_dataset_and_pairwise(1000, 0.0, 1);
    test_dataset_and_pairwise(1000, 1.0, 1);
    test_dataset_and_pairwise(4096, 0.05, 1);
    test_dataset_and_pairwise(32768, 0.05, 0);

    printf("\n%d dung, %d sai: %s\n", n_pass, n_fail, n_fail ? "FAIL" : "PASS");
    return n_fail != 0;
}
