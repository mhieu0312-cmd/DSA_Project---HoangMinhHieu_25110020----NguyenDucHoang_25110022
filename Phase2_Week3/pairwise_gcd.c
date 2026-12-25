/* Tim khoa RSA yeu bang cach tinh GCD moi cap khoa: n(n-1)/2 lan goi GCD.
   Dung lam moc so sanh voi Batch GCD, va khoi phuc khoa bi mat tu thua so tim duoc. */

#include "pairwise_gcd.h"
#include <string.h>

static inline uint64_t gcd_euclid(uint64_t a, uint64_t b)
{
    while (b != 0) {
        uint64_t r = a % b;
        a = b;
        b = r;
    }
    return a;
}

/* Binary GCD bo re nhanh, lay tu Phase2_Week2/gcd_ctz_bench.c */
static inline uint64_t gcd_branchless(uint64_t a, uint64_t b)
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

/* Giu gia tri lon nhat: khoa trung cho g = N nen luon duoc uu tien hon 1 thua so */
static inline void record(uint64_t *factor, uint64_t g)
{
    if (g > *factor) *factor = g;
}

static size_t count_weak(const uint64_t *factors, size_t n)
{
    size_t c = 0;
    for (size_t i = 0; i < n; i++) c += factors[i] > 0;
    return c;
}

size_t pairwise_gcd_euclid(const uint64_t *moduli, size_t n, uint64_t *factors_out)
{
    memset(factors_out, 0, n * sizeof *factors_out);
    for (size_t i = 0; i < n; i++)
        for (size_t j = i + 1; j < n; j++) {
            uint64_t g = gcd_euclid(moduli[i], moduli[j]);
            if (g > 1) {
                record(&factors_out[i], g);
                record(&factors_out[j], g);
            }
        }
    return count_weak(factors_out, n);
}

size_t pairwise_gcd_branchless(const uint64_t *moduli, size_t n, uint64_t *factors_out)
{
    memset(factors_out, 0, n * sizeof *factors_out);
    for (size_t i = 0; i < n; i++)
        for (size_t j = i + 1; j < n; j++) {
            uint64_t g = gcd_branchless(moduli[i], moduli[j]);
            if (g > 1) {
                record(&factors_out[i], g);
                record(&factors_out[j], g);
            }
        }
    return count_weak(factors_out, n);
}

static uint64_t mul_mod(uint64_t a, uint64_t b, uint64_t n)
{
    return (uint64_t)((__uint128_t)a * b % n);
}

static uint64_t pow_mod(uint64_t base, uint64_t exp, uint64_t n)
{
    uint64_t r = 1 % n, b = base % n;
    for (; exp > 0; exp >>= 1) {
        if (exp & 1) r = mul_mod(r, b, n);
        b = mul_mod(b, b, n);
    }
    return r;
}

/* Extended Euclid: a^-1 mod m, tra ve 0 neu khong co nghich dao */
static uint64_t mod_inverse(uint64_t a, uint64_t m)
{
    uint64_t r0 = m, r1 = a % m;
    __int128_t t0 = 0, t1 = 1;
    while (r1 != 0) {
        uint64_t q = r0 / r1, r = r0 % r1;
        __int128_t t = t0 - (__int128_t)q * t1;
        r0 = r1; r1 = r;
        t0 = t1; t1 = t;
    }
    if (r0 != 1) return 0;
    return (uint64_t)(t0 < 0 ? t0 + m : t0);
}

int rsa_recover_and_verify(uint64_t N, uint64_t e, uint64_t factor_p,
                           uint64_t *d_out, uint64_t test_msg)
{
    if (factor_p <= 1 || factor_p >= N || N % factor_p != 0) return 0;
    uint64_t q = N / factor_p;
    if (q == factor_p) return 0;

    uint64_t phi = (factor_p - 1) * (q - 1);
    if (phi <= 1) return 0;
    uint64_t d = mod_inverse(e, phi);
    if (d == 0) return 0;

    uint64_t m = test_msg % N;
    if (pow_mod(pow_mod(m, e, N), d, N) != m) return 0;
    if (d_out != NULL) *d_out = d;
    return 1;
}
