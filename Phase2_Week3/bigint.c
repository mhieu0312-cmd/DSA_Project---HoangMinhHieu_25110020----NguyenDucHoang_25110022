/* Phase2_Week3 - Pure C11 Arbitrary-Precision Unsigned Integer Library (base 2^64)
   Designed for Heninger et al. (2012) Batch GCD (Product Tree & Remainder Tree)
*/

#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "bigint.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define KARATSUBA_MUL_THRESH 32U
#define KARATSUBA_SQR_THRESH 32U
#define DIV_FAST_THRESH      64U
#define DIV_NEWTON_BASE      32U

/* ============================================================================
   Memory & normalization helpers
   ============================================================================ */

static void *xmalloc(size_t bytes)
{
    void *p = malloc(bytes ? bytes : 1U);
    if (!p) {
        fprintf(stderr, "bigint: out of memory allocating %llu bytes\n",
                (unsigned long long)bytes);
        exit(1);
    }
    return p;
}

static void bi_reserve(bigint_t *a, size_t need)
{
    if (need <= a->cap) return;
    size_t ncap = a->cap ? a->cap : 4U;
    while (ncap < need) {
        if (ncap > (SIZE_MAX / 2U)) {
            ncap = need;
            break;
        }
        ncap *= 2U;
    }
    uint64_t *nd = (uint64_t *)realloc(a->d, ncap * sizeof(uint64_t));
    if (!nd) {
        fprintf(stderr, "bigint: out of memory reserving %llu limbs\n",
                (unsigned long long)ncap);
        exit(1);
    }
    a->d = nd;
    a->cap = ncap;
}

static inline void bi_norm(bigint_t *a)
{
    while (a->len > 0U && a->d[a->len - 1U] == 0ULL) {
        a->len--;
    }
}

static inline size_t u64_norm_len(const uint64_t *p, size_t n)
{
    while (n > 0U && p[n - 1U] == 0ULL) {
        n--;
    }
    return n;
}

/* ============================================================================
   Lifecycle & conversions
   ============================================================================ */

void bi_init(bigint_t *a)
{
    a->d = NULL;
    a->len = 0U;
    a->cap = 0U;
}

void bi_free(bigint_t *a)
{
    free(a->d);
    a->d = NULL;
    a->len = 0U;
    a->cap = 0U;
}

void bi_zero(bigint_t *a)
{
    a->len = 0U;
}

void bi_from_u64(bigint_t *a, uint64_t val)
{
    if (val == 0ULL) {
        a->len = 0U;
        return;
    }
    bi_reserve(a, 1U);
    a->d[0] = val;
    a->len = 1U;
}

void bi_from_u128(bigint_t *a, __uint128_t val)
{
    if (val == 0U) {
        a->len = 0U;
        return;
    }
    uint64_t lo = (uint64_t)val;
    uint64_t hi = (uint64_t)(val >> 64);
    if (hi == 0ULL) {
        bi_reserve(a, 1U);
        a->d[0] = lo;
        a->len = 1U;
    } else {
        bi_reserve(a, 2U);
        a->d[0] = lo;
        a->d[1] = hi;
        a->len = 2U;
    }
}

void bi_copy(bigint_t *dst, const bigint_t *src)
{
    if (dst == src) return;
    if (src->len == 0U) {
        dst->len = 0U;
        return;
    }
    bi_reserve(dst, src->len);
    memcpy(dst->d, src->d, src->len * sizeof(uint64_t));
    dst->len = src->len;
}

void bi_swap(bigint_t *a, bigint_t *b)
{
    bigint_t t = *a;
    *a = *b;
    *b = t;
}

int bi_is_zero(const bigint_t *a)
{
    return a->len == 0U;
}

int bi_cmp(const bigint_t *a, const bigint_t *b)
{
    if (a->len != b->len) {
        return (a->len < b->len) ? -1 : 1;
    }
    for (size_t i = a->len; i > 0U; i--) {
        uint64_t av = a->d[i - 1U];
        uint64_t bv = b->d[i - 1U];
        if (av != bv) {
            return (av < bv) ? -1 : 1;
        }
    }
    return 0;
}

size_t bi_bitlen(const bigint_t *a)
{
    if (a->len == 0U) return 0U;
    uint64_t top = a->d[a->len - 1U];
    return (a->len - 1U) * 64U + (size_t)(64 - __builtin_clzll(top));
}

__uint128_t bi_to_u128(const bigint_t *a)
{
    if (a->len == 0U) return 0U;
    if (a->len == 1U) return (__uint128_t)a->d[0];
    return ((__uint128_t)a->d[1] << 64) | (__uint128_t)a->d[0];
}

/* ============================================================================
   Low-level raw limb arithmetic (no heap allocation)
   ============================================================================ */

/* out[0..an-1] = a[0..an-1] + b[0..bn-1] (an >= bn), returns carry (0 or 1) */
static uint64_t u64_add(uint64_t *out, const uint64_t *a, size_t an,
                        const uint64_t *b, size_t bn)
{
    __uint128_t carry = 0U;
    size_t i = 0U;
    for (; i < bn; i++) {
        carry += (__uint128_t)a[i] + b[i];
        out[i] = (uint64_t)carry;
        carry >>= 64;
    }
    for (; i < an; i++) {
        carry += (__uint128_t)a[i];
        out[i] = (uint64_t)carry;
        carry >>= 64;
    }
    return (uint64_t)carry;
}

/* out[0..an-1] = a[0..an-1] - b[0..bn-1] (an >= bn), returns borrow (0 or 1) */
static uint64_t u64_sub(uint64_t *out, const uint64_t *a, size_t an,
                        const uint64_t *b, size_t bn)
{
    uint64_t borrow = 0ULL;
    size_t i = 0U;
    for (; i < bn; i++) {
        __uint128_t diff = (__uint128_t)a[i] - b[i] - borrow;
        out[i] = (uint64_t)diff;
        borrow = (uint64_t)(diff >> 127);
    }
    for (; i < an; i++) {
        __uint128_t diff = (__uint128_t)a[i] - borrow;
        out[i] = (uint64_t)diff;
        borrow = (uint64_t)(diff >> 127);
    }
    return borrow;
}

/* Add b[0..bn-1] in-place into acc[0..acc_n-1] (acc_n >= bn), propagating carry */
static void u64_add_inplace(uint64_t *acc, size_t acc_n, const uint64_t *b, size_t bn)
{
    __uint128_t carry = 0U;
    size_t i = 0U;
    for (; i < bn; i++) {
        carry += (__uint128_t)acc[i] + b[i];
        acc[i] = (uint64_t)carry;
        carry >>= 64;
    }
    for (; carry != 0U && i < acc_n; i++) {
        carry += (__uint128_t)acc[i];
        acc[i] = (uint64_t)carry;
        carry >>= 64;
    }
}

/* ============================================================================
   Public addition, subtraction, and shifts (all aliasing-safe)
   ============================================================================ */

void bi_add(bigint_t *r, const bigint_t *a, const bigint_t *b)
{
    if (a->len < b->len) {
        const bigint_t *t = a;
        a = b;
        b = t;
    }
    if (a->len == 0U) {
        r->len = 0U;
        return;
    }
    size_t an = a->len;
    size_t bn = b->len;
    bi_reserve(r, an + 1U);
    uint64_t c = u64_add(r->d, a->d, an, b->d, bn);
    if (c) {
        r->d[an] = c;
        r->len = an + 1U;
    } else {
        r->len = an;
    }
}

void bi_sub(bigint_t *r, const bigint_t *a, const bigint_t *b)
{
    if (b->len == 0U) {
        bi_copy(r, a);
        return;
    }
    size_t an = a->len;
    size_t bn = b->len;
    if (an < bn) {
        fprintf(stderr, "bigint: underflow in bi_sub (a < b)\n");
        exit(1);
    }
    bi_reserve(r, an);
    uint64_t borrow = u64_sub(r->d, a->d, an, b->d, bn);
    if (borrow) {
        fprintf(stderr, "bigint: underflow in bi_sub (a < b)\n");
        exit(1);
    }
    r->len = an;
    bi_norm(r);
}

static void bi_add_u64_inplace(bigint_t *a, uint64_t val)
{
    if (val == 0ULL) return;
    if (a->len == 0U) {
        bi_from_u64(a, val);
        return;
    }
    bi_reserve(a, a->len + 1U);
    __uint128_t carry = (__uint128_t)val;
    for (size_t i = 0U; i < a->len && carry != 0U; i++) {
        carry += a->d[i];
        a->d[i] = (uint64_t)carry;
        carry >>= 64;
    }
    if (carry != 0U) {
        a->d[a->len++] = (uint64_t)carry;
    }
}

static void bi_sub_u64_inplace(bigint_t *a, uint64_t val)
{
    if (val == 0ULL) return;
    uint64_t borrow = val;
    for (size_t i = 0U; i < a->len && borrow != 0ULL; i++) {
        __uint128_t diff = (__uint128_t)a->d[i] - borrow;
        a->d[i] = (uint64_t)diff;
        borrow = (uint64_t)(diff >> 127);
    }
    bi_norm(a);
}

void bi_shl_limbs(bigint_t *r, const bigint_t *a, size_t k)
{
    if (a->len == 0U) {
        r->len = 0U;
        return;
    }
    if (k == 0U) {
        bi_copy(r, a);
        return;
    }
    size_t an = a->len;
    bi_reserve(r, an + k);
    memmove(r->d + k, a->d, an * sizeof(uint64_t));
    memset(r->d, 0, k * sizeof(uint64_t));
    r->len = an + k;
}

void bi_shr_limbs(bigint_t *r, const bigint_t *a, size_t k)
{
    if (k >= a->len) {
        r->len = 0U;
        return;
    }
    if (k == 0U) {
        bi_copy(r, a);
        return;
    }
    size_t nlen = a->len - k;
    bi_reserve(r, nlen);
    memmove(r->d, a->d + k, nlen * sizeof(uint64_t));
    r->len = nlen;
}

void bi_shl_bits(bigint_t *r, const bigint_t *a, size_t bits)
{
    if (a->len == 0U) {
        r->len = 0U;
        return;
    }
    if (bits == 0U) {
        bi_copy(r, a);
        return;
    }
    size_t limb_s = bits / 64U;
    unsigned bit_s = (unsigned)(bits % 64U);
    if (bit_s == 0U) {
        bi_shl_limbs(r, a, limb_s);
        return;
    }
    size_t an = a->len;
    unsigned rshift = 64U - bit_s;
    bi_reserve(r, an + limb_s + 1U);

    uint64_t top = a->d[an - 1U] >> rshift;
    for (size_t i = an - 1U; i > 0U; i--) {
        r->d[i + limb_s] = (a->d[i] << bit_s) | (a->d[i - 1U] >> rshift);
    }
    r->d[limb_s] = a->d[0] << bit_s;
    if (limb_s > 0U) {
        memset(r->d, 0, limb_s * sizeof(uint64_t));
    }
    if (top != 0ULL) {
        r->d[an + limb_s] = top;
        r->len = an + limb_s + 1U;
    } else {
        r->len = an + limb_s;
    }
}

void bi_shr_bits(bigint_t *r, const bigint_t *a, size_t bits)
{
    if (a->len == 0U) {
        r->len = 0U;
        return;
    }
    if (bits == 0U) {
        bi_copy(r, a);
        return;
    }
    size_t limb_s = bits / 64U;
    unsigned bit_s = (unsigned)(bits % 64U);
    if (limb_s >= a->len) {
        r->len = 0U;
        return;
    }
    if (bit_s == 0U) {
        bi_shr_limbs(r, a, limb_s);
        return;
    }
    size_t nlen = a->len - limb_s;
    unsigned lshift = 64U - bit_s;
    bi_reserve(r, nlen);

    for (size_t i = 0U; i + 1U < nlen; i++) {
        r->d[i] = (a->d[i + limb_s] >> bit_s) | (a->d[i + limb_s + 1U] << lshift);
    }
    r->d[nlen - 1U] = a->d[a->len - 1U] >> bit_s;
    r->len = nlen;
    bi_norm(r);
}

/* ============================================================================
   Schoolbook & Karatsuba Multiplication and Squaring
   ============================================================================ */

/* out[0..an+bn-1] = a[0..an-1] * b[0..bn-1]; out must not alias a or b */
static void u64_mul_schoolbook(uint64_t *out,
                               const uint64_t *a, size_t an,
                               const uint64_t *b, size_t bn)
{
    memset(out, 0, (an + bn) * sizeof(uint64_t));
    for (size_t i = 0U; i < an; i++) {
        uint64_t ai = a[i];
        if (ai == 0ULL) continue;
        __uint128_t carry = 0U;
        for (size_t j = 0U; j < bn; j++) {
            __uint128_t prod = (__uint128_t)ai * b[j] + out[i + j] + carry;
            out[i + j] = (uint64_t)prod;
            carry = prod >> 64;
        }
        out[i + bn] = (uint64_t)carry;
    }
}

/* out[0..2*n-1] = a[0..n-1]^2; computes off-diagonals once, doubles, adds diagonals */
static void u64_sqr_schoolbook(uint64_t *out, const uint64_t *a, size_t n)
{
    memset(out, 0, (2U * n) * sizeof(uint64_t));

    /* 1. Strictly upper-triangular cross products a[i]*a[j] for i < j */
    for (size_t i = 0U; i < n; i++) {
        uint64_t ai = a[i];
        if (ai == 0ULL) continue;
        __uint128_t carry = 0U;
        for (size_t j = i + 1U; j < n; j++) {
            __uint128_t prod = (__uint128_t)ai * a[j] + out[i + j] + carry;
            out[i + j] = (uint64_t)prod;
            carry = prod >> 64;
        }
        size_t pos = i + n;
        while (carry != 0U && pos < 2U * n) {
            carry += out[pos];
            out[pos] = (uint64_t)carry;
            carry >>= 64;
            pos++;
        }
    }

    /* 2. Double the cross products (shift left by 1 bit) */
    uint64_t carry_bit = 0ULL;
    for (size_t i = 0U; i < 2U * n; i++) {
        uint64_t v = out[i];
        out[i] = (v << 1) | carry_bit;
        carry_bit = v >> 63;
    }

    /* 3. Add diagonal squares a[i]^2 at positions 2*i and 2*i + 1 */
    __uint128_t carry = 0U;
    for (size_t i = 0U; i < n; i++) {
        __uint128_t sq = (__uint128_t)a[i] * a[i];
        __uint128_t lo = (__uint128_t)out[2U * i] + (uint64_t)sq + carry;
        out[2U * i] = (uint64_t)lo;
        __uint128_t hi = (__uint128_t)out[2U * i + 1U] + (sq >> 64) + (lo >> 64);
        out[2U * i + 1U] = (uint64_t)hi;
        carry = hi >> 64;
    }
}

/* Generous upper bound on scratch limbs needed for Karatsuba of max operand size n */
static size_t karatsuba_scratch_size(size_t n)
{
    size_t total = 0U;
    while (n >= KARATSUBA_MUL_THRESH) {
        total += 2U * n + 12U;
        n = n / 2U + 2U;
    }
    return total + 64U;
}

/* Recursive Karatsuba multiplication: out[0..an+bn-1] = a[0..an-1] * b[0..bn-1]
   Requires an >= bn > 0, out does not alias a or b. */
static void u64_mul_karatsuba(uint64_t *out,
                              const uint64_t *a, size_t an,
                              const uint64_t *b, size_t bn,
                              uint64_t *scratch)
{
    if (an < bn) {
        const uint64_t *tp = a; a = b; b = tp;
        size_t tn = an; an = bn; bn = tn;
    }
    if (bn == 0U) {
        memset(out, 0, (an + bn) * sizeof(uint64_t));
        return;
    }
    if (bn < KARATSUBA_MUL_THRESH) {
        u64_mul_schoolbook(out, a, an, b, bn);
        return;
    }

    /* Unbalanced optimization: slice a into blocks of size bn */
    if (an >= 2U * bn) {
        memset(out, 0, (an + bn) * sizeof(uint64_t));
        uint64_t *prod = scratch;
        uint64_t *sub_scratch = scratch + 2U * bn;

        size_t off = 0U;
        while (off < an) {
            size_t chunk = (an - off >= bn) ? bn : (an - off);
            u64_mul_karatsuba(prod, a + off, chunk, b, bn, sub_scratch);
            u64_add_inplace(out + off, an + bn - off, prod, chunk + bn);
            off += chunk;
        }
        return;
    }

    /* Balanced Karatsuba: bn <= an < 2*bn => m = an / 2 < bn */
    size_t m = an / 2U;
    size_t a0n = m;
    size_t a1n = an - m; /* m or m + 1 */
    size_t b0n = m;
    size_t b1n = bn - m; /* 1 .. a1n */

    /* z0 = a0 * b0 directly into out[0 .. 2*m - 1] */
    u64_mul_karatsuba(out, a, a0n, b, b0n, scratch);

    /* z2 = a1 * b1 directly into out[2*m .. an + bn - 1] */
    u64_mul_karatsuba(out + 2U * m, a + m, a1n, b + m, b1n, scratch);

    /* sa = a0 + a1 (length <= a1n + 1), sb = b0 + b1 (length <= max(b0n, b1n) + 1) */
    uint64_t *sa = scratch;
    uint64_t ca = u64_add(sa, a + m, a1n, a, a0n);
    size_t sa_len = a1n;
    if (ca) sa[sa_len++] = ca;
    sa_len = u64_norm_len(sa, sa_len);

    size_t bmax = (b0n >= b1n) ? b0n : b1n;
    uint64_t *sb = sa + (a1n + 1U);
    uint64_t cb = (b0n >= b1n)
                  ? u64_add(sb, b, b0n, b + m, b1n)
                  : u64_add(sb, b + m, b1n, b, b0n);
    size_t sb_len = bmax;
    if (cb) sb[sb_len++] = cb;
    sb_len = u64_norm_len(sb, sb_len);

    uint64_t *z1 = sb + (bmax + 1U);
    size_t z1_cap = (a1n + 1U) + (bmax + 1U);
    uint64_t *next_scratch = z1 + z1_cap;

    if (sa_len > 0U && sb_len > 0U) {
        size_t z1_len = sa_len + sb_len;
        u64_mul_karatsuba(z1, sa, sa_len, sb, sb_len, next_scratch);

        /* z1 = z1 - z0 - z2 (non-negative = a0*b1 + a1*b0) */
        size_t z0_len = u64_norm_len(out, 2U * m);
        if (z0_len > 0U) {
            u64_sub(z1, z1, z1_len, out, z0_len);
        }
        size_t z2_len = u64_norm_len(out + 2U * m, a1n + b1n);
        if (z2_len > 0U) {
            u64_sub(z1, z1, z1_len, out + 2U * m, z2_len);
        }
        z1_len = u64_norm_len(z1, z1_len);
        if (z1_len > 0U) {
            u64_add_inplace(out + m, an + bn - m, z1, z1_len);
        }
    }
}

/* Recursive Karatsuba squaring: out[0..2*n-1] = a[0..n-1]^2 */
static void u64_sqr_karatsuba(uint64_t *out, const uint64_t *a, size_t n, uint64_t *scratch)
{
    if (n == 0U) return;
    if (n < KARATSUBA_SQR_THRESH) {
        u64_sqr_schoolbook(out, a, n);
        return;
    }

    size_t m = n / 2U;
    size_t a0n = m;
    size_t a1n = n - m; /* m or m + 1 */

    /* z0 = a0^2 in out[0 .. 2*m - 1], z2 = a1^2 in out[2*m .. 2*n - 1] */
    u64_sqr_karatsuba(out, a, a0n, scratch);
    u64_sqr_karatsuba(out + 2U * m, a + m, a1n, scratch);

    /* sa = a0 + a1 */
    uint64_t *sa = scratch;
    uint64_t ca = u64_add(sa, a + m, a1n, a, a0n);
    size_t sa_len = a1n;
    if (ca) sa[sa_len++] = ca;
    sa_len = u64_norm_len(sa, sa_len);

    uint64_t *z1 = sa + (a1n + 1U);
    size_t z1_cap = 2U * (a1n + 1U);
    uint64_t *next_scratch = z1 + z1_cap;

    if (sa_len > 0U) {
        size_t z1_len = 2U * sa_len;
        u64_sqr_karatsuba(z1, sa, sa_len, next_scratch);

        size_t z0_len = u64_norm_len(out, 2U * m);
        if (z0_len > 0U) {
            u64_sub(z1, z1, z1_len, out, z0_len);
        }
        size_t z2_len = u64_norm_len(out + 2U * m, 2U * a1n);
        if (z2_len > 0U) {
            u64_sub(z1, z1, z1_len, out + 2U * m, z2_len);
        }
        z1_len = u64_norm_len(z1, z1_len);
        if (z1_len > 0U) {
            u64_add_inplace(out + m, 2U * n - m, z1, z1_len);
        }
    }
}

void bi_mul(bigint_t *r, const bigint_t *a, const bigint_t *b)
{
    if (a->len == 0U || b->len == 0U) {
        r->len = 0U;
        return;
    }
    if (a == b) {
        bi_sqr(r, a);
        return;
    }

    size_t an = a->len;
    size_t bn = b->len;
    size_t out_n = an + bn;
    int alias = (r == a || r == b);

    uint64_t *out_buf = NULL;
    if (alias) {
        out_buf = (uint64_t *)xmalloc(out_n * sizeof(uint64_t));
    } else {
        bi_reserve(r, out_n);
        out_buf = r->d;
    }

    size_t min_n = (an < bn) ? an : bn;
    if (min_n < KARATSUBA_MUL_THRESH) {
        u64_mul_schoolbook(out_buf, a->d, an, b->d, bn);
    } else {
        size_t max_n = (an > bn) ? an : bn;
        size_t sc_n = karatsuba_scratch_size(max_n);
        uint64_t *scratch = (uint64_t *)xmalloc(sc_n * sizeof(uint64_t));
        u64_mul_karatsuba(out_buf, a->d, an, b->d, bn, scratch);
        free(scratch);
    }

    if (alias) {
        free(r->d);
        r->d = out_buf;
        r->cap = out_n;
    }
    r->len = out_n;
    bi_norm(r);
}

void bi_sqr(bigint_t *r, const bigint_t *a)
{
    if (a->len == 0U) {
        r->len = 0U;
        return;
    }
    size_t n = a->len;
    size_t out_n = 2U * n;
    int alias = (r == a);

    uint64_t *out_buf = NULL;
    if (alias) {
        out_buf = (uint64_t *)xmalloc(out_n * sizeof(uint64_t));
    } else {
        bi_reserve(r, out_n);
        out_buf = r->d;
    }

    if (n < KARATSUBA_SQR_THRESH) {
        u64_sqr_schoolbook(out_buf, a->d, n);
    } else {
        size_t sc_n = karatsuba_scratch_size(n);
        uint64_t *scratch = (uint64_t *)xmalloc(sc_n * sizeof(uint64_t));
        u64_sqr_karatsuba(out_buf, a->d, n, scratch);
        free(scratch);
    }

    if (alias) {
        free(r->d);
        r->d = out_buf;
        r->cap = out_n;
    }
    r->len = out_n;
    bi_norm(r);
}

/* ============================================================================
   Division: 1-limb fast path, Knuth Algorithm D, and Newton-Raphson / Barrett
   ============================================================================ */

/* Fast path for 1-limb divisor d > 0 */
static void bi_divmod_u64(bigint_t *q, bigint_t *r, const bigint_t *a, uint64_t d)
{
    size_t n = a->len;
    if (n == 0U) {
        if (q) q->len = 0U;
        if (r) r->len = 0U;
        return;
    }

    uint64_t rem = 0ULL;
    if (q) {
        bi_reserve(q, n);
        for (size_t i = n; i > 0U; i--) {
            __uint128_t cur = ((__uint128_t)rem << 64) | a->d[i - 1U];
            q->d[i - 1U] = (uint64_t)(cur / d);
            rem = (uint64_t)(cur % d);
        }
        q->len = n;
        bi_norm(q);
    } else {
        for (size_t i = n; i > 0U; i--) {
            __uint128_t cur = ((__uint128_t)rem << 64) | a->d[i - 1U];
            rem = (uint64_t)(cur % d);
        }
    }

    if (r) {
        bi_from_u64(r, rem);
    }
}

/* Knuth Algorithm D: exact division for a >= b, b->len >= 2 (supports aliasing) */
static void bi_divmod_knuth(bigint_t *q, bigint_t *r, const bigint_t *a, const bigint_t *b)
{
    size_t m = a->len;
    size_t n = b->len;
    size_t qlen = m - n + 1U;

    unsigned shift = (unsigned)__builtin_clzll(b->d[n - 1U]);

    uint64_t *un = (uint64_t *)xmalloc((m + 1U) * sizeof(uint64_t));
    uint64_t *vn = (uint64_t *)xmalloc(n * sizeof(uint64_t));
    uint64_t *qd = q ? (uint64_t *)xmalloc(qlen * sizeof(uint64_t)) : NULL;

    /* Normalize: vn = b << shift, un = a << shift */
    if (shift == 0U) {
        memcpy(vn, b->d, n * sizeof(uint64_t));
        memcpy(un, a->d, m * sizeof(uint64_t));
        un[m] = 0ULL;
    } else {
        unsigned rsh = 64U - shift;
        for (size_t i = n - 1U; i > 0U; i--) {
            vn[i] = (b->d[i] << shift) | (b->d[i - 1U] >> rsh);
        }
        vn[0] = b->d[0] << shift;

        un[m] = a->d[m - 1U] >> rsh;
        for (size_t i = m - 1U; i > 0U; i--) {
            un[i] = (a->d[i] << shift) | (a->d[i - 1U] >> rsh);
        }
        un[0] = a->d[0] << shift;
    }

    uint64_t vn1 = vn[n - 1U];
    uint64_t vn2 = vn[n - 2U];

    for (size_t jj = qlen; jj > 0U; jj--) {
        size_t j = jj - 1U;
        uint64_t u2 = un[j + n];
        uint64_t u1 = un[j + n - 1U];
        uint64_t u0 = un[j + n - 2U];

        __uint128_t qhat, rhat;
        if (u2 >= vn1) {
            qhat = (__uint128_t)UINT64_MAX;
            rhat = (__uint128_t)u1 + vn1;
        } else {
            __uint128_t num = ((__uint128_t)u2 << 64) | u1;
            qhat = num / vn1;
            rhat = num % vn1;
        }

        while (rhat < ((__uint128_t)1U << 64) &&
               qhat * vn2 > ((rhat << 64) | u0)) {
            qhat--;
            rhat += vn1;
        }

        /* Multiply and subtract: un[j .. j+n] -= qhat * vn[0 .. n-1] */
        uint64_t qh = (uint64_t)qhat;
        __uint128_t borrow = 0U;
        for (size_t i = 0U; i < n; i++) {
            __uint128_t p = (__uint128_t)qh * vn[i] + borrow;
            uint64_t p_lo = (uint64_t)p;
            uint64_t p_hi = (uint64_t)(p >> 64);
            uint64_t ui = un[j + i];
            un[j + i] = ui - p_lo;
            borrow = (__uint128_t)p_hi + (ui < p_lo ? 1ULL : 0ULL);
        }
        uint64_t top_u = un[j + n];
        un[j + n] = top_u - (uint64_t)borrow;

        if (top_u < (uint64_t)borrow) {
            /* Rare add-back when qhat was 1 too large */
            qh--;
            __uint128_t carry = 0U;
            for (size_t i = 0U; i < n; i++) {
                carry += (__uint128_t)un[j + i] + vn[i];
                un[j + i] = (uint64_t)carry;
                carry >>= 64;
            }
            un[j + n] += (uint64_t)carry;
        }

        if (qd) qd[j] = qh;
    }

    if (q) {
        free(q->d);
        q->d = qd;
        q->len = qlen;
        q->cap = qlen;
        bi_norm(q);
    }

    if (r) {
        bi_reserve(r, n);
        if (shift == 0U) {
            memcpy(r->d, un, n * sizeof(uint64_t));
        } else {
            unsigned lsh = 64U - shift;
            for (size_t i = 0U; i + 1U < n; i++) {
                r->d[i] = (un[i] >> shift) | (un[i + 1U] << lsh);
            }
            r->d[n - 1U] = un[n - 1U] >> shift;
        }
        r->len = n;
        bi_norm(r);
    }

    free(un);
    free(vn);
}

/* Compute approximate reciprocal inv ~ floor(2^(128*n) / bn) with |inv - 2^(128*n)/bn| <= 2,
   where bn has n limbs and top bit set (2^(64n-1) <= bn < 2^(64n)).
   Complexity: O(M(n)) via recursive Newton-Raphson doubling. */
static void bi_reciprocal_norm(bigint_t *inv, const bigint_t *bn)
{
    size_t n = bn->len;

    if (n < DIV_NEWTON_BASE) {
        bigint_t num;
        bi_init(&num);
        bi_reserve(&num, 2U * n + 1U);
        memset(num.d, 0, 2U * n * sizeof(uint64_t));
        num.d[2U * n] = 1ULL;
        num.len = 2U * n + 1U;

        if (n == 1U) {
            bi_divmod_u64(inv, NULL, &num, bn->d[0]);
        } else {
            bi_divmod_knuth(inv, NULL, &num, bn);
        }
        bi_free(&num);
        return;
    }

    /* Choose h = n/2 + 1 (< n for n >= 3) so 2*h >= n + 2 => quadratic error << 1 */
    size_t h = n / 2U + 1U;

    bigint_t b_hi, x0, t, e, e_hi, prod, corr;
    bi_init(&b_hi);
    bi_init(&x0);
    bi_init(&t);
    bi_init(&e);
    bi_init(&e_hi);
    bi_init(&prod);
    bi_init(&corr);

    bi_shr_limbs(&b_hi, bn, n - h);
    bi_reciprocal_norm(&x0, &b_hi);

    /* Residual e = 2^(64*(n + h)) - bn * x0 (signed: neg_e = 1 iff bn * x0 >= 2^(64*(n+h))) */
    bi_mul(&t, bn, &x0);
    size_t p_idx = n + h;
    int neg_e = 0;

    if (t.len > p_idx) {
        neg_e = 1;
        bi_copy(&e, &t);
        e.d[p_idx] -= 1ULL;
        bi_norm(&e);
    } else {
        neg_e = 0;
        /* e = 2^(64*p_idx) - t */
        bi_reserve(&e, p_idx);
        uint64_t borrow = 0ULL;
        for (size_t i = 0U; i < p_idx; i++) {
            uint64_t ti = (i < t.len) ? t.d[i] : 0ULL;
            __uint128_t diff = (__uint128_t)0U - ti - borrow;
            e.d[i] = (uint64_t)diff;
            borrow = (uint64_t)(diff >> 127);
        }
        e.len = p_idx;
        bi_norm(&e);
    }

    /* corr = floor((x0 * |e|) / 2^(128*h)), dropping low (n - h - 1) limbs of |e| (error < 2^-191) */
    size_t drop = (n > h + 1U) ? (n - h - 1U) : 0U;
    bi_shr_limbs(&e_hi, &e, drop);
    bi_mul(&prod, &x0, &e_hi);
    bi_shr_limbs(&corr, &prod, 2U * h - drop);

    bi_shl_limbs(inv, &x0, n - h);
    if (neg_e) {
        bi_sub(inv, inv, &corr);
    } else {
        bi_add(inv, inv, &corr);
    }

    bi_free(&b_hi);
    bi_free(&x0);
    bi_free(&t);
    bi_free(&e);
    bi_free(&e_hi);
    bi_free(&prod);
    bi_free(&corr);
}

/* Exact 2n-by-n Barrett division step using precomputed normalized reciprocal inv:
   Requires an < bn * 2^(64*n) (so an->len <= 2*n), bn->len == n (normalized). */
static void bi_divmod_barrett_2n1n(bigint_t *q_out, bigint_t *r_out,
                                   const bigint_t *an, const bigint_t *bn,
                                   const bigint_t *inv)
{
    if (bi_cmp(an, bn) < 0) {
        if (q_out) q_out->len = 0U;
        if (r_out) bi_copy(r_out, an);
        return;
    }

    size_t n = bn->len;
    bigint_t a_top, prod_q, q_est, prod, rem;
    bi_init(&a_top);
    bi_init(&prod_q);
    bi_init(&q_est);
    bi_init(&prod);
    bi_init(&rem);

    /* q_est = floor((floor(an / B^(n-1)) * inv) / B^(n+1)) */
    bi_shr_limbs(&a_top, an, n - 1U);
    bi_mul(&prod_q, &a_top, inv);
    bi_shr_limbs(&q_est, &prod_q, n + 1U);

    bi_mul(&prod, &q_est, bn);

    /* At most 2 decrements if q_est overshot slightly (hard cap prevents runaway) */
    int adj_down = 0;
    while (bi_cmp(&prod, an) > 0) {
        if (++adj_down > 16) {
            fprintf(stderr, "bigint: barrett downward adjustment overflow (n=%llu)\n",
                    (unsigned long long)n);
            exit(1);
        }
        bi_sub_u64_inplace(&q_est, 1ULL);
        bi_sub(&prod, &prod, bn);
    }

    bi_sub(&rem, an, &prod);

    /* At most 4 increments if q_est undershot slightly (hard cap prevents runaway) */
    int adj_up = 0;
    while (bi_cmp(&rem, bn) >= 0) {
        if (++adj_up > 16) {
            fprintf(stderr, "bigint: barrett upward adjustment overflow (n=%llu)\n",
                    (unsigned long long)n);
            exit(1);
        }
        bi_sub(&rem, &rem, bn);
        bi_add_u64_inplace(&q_est, 1ULL);
    }

    if (q_out) bi_swap(q_out, &q_est);
    if (r_out) bi_swap(r_out, &rem);

    bi_free(&a_top);
    bi_free(&prod_q);
    bi_free(&q_est);
    bi_free(&prod);
    bi_free(&rem);
}

/* Fast Newton-Raphson / Barrett division for large divisors (b->len >= DIV_FAST_THRESH) */
static void bi_divmod_newton(bigint_t *q, bigint_t *r, const bigint_t *a, const bigint_t *b)
{
    size_t n = b->len;
    unsigned shift = (unsigned)__builtin_clzll(b->d[n - 1U]);

    bigint_t an, bn, inv, rem;
    bi_init(&an);
    bi_init(&bn);
    bi_init(&inv);
    bi_init(&rem);

    bi_shl_bits(&an, a, (size_t)shift);
    bi_shl_bits(&bn, b, (size_t)shift);
    bi_reciprocal_norm(&inv, &bn);

    size_t m = an.len;
    if (m <= 2U * n) {
        /* Single 2n-by-n Barrett step (primary fast path for Batch GCD Remainder Tree) */
        bigint_t q_tmp;
        bi_init(&q_tmp);
        bi_divmod_barrett_2n1n(q ? &q_tmp : NULL, &rem, &an, &bn, &inv);
        if (q) bi_swap(q, &q_tmp);
        bi_free(&q_tmp);
    } else {
        /* Multi-chunk base-B^n division reusing the single precomputed reciprocal */
        size_t q_cap = m - n + 1U;
        uint64_t *qd = q ? (uint64_t *)xmalloc(q_cap * sizeof(uint64_t)) : NULL;
        if (qd) memset(qd, 0, q_cap * sizeof(uint64_t));

        bigint_t q_chunk;
        bi_init(&q_chunk);

        size_t num_chunks = (m + n - 1U) / n;
        for (size_t ci = num_chunks; ci > 0U; ci--) {
            size_t off = (ci - 1U) * n;
            size_t clen = (off + n <= m) ? n : (m - off);

            /* rem = (rem << clen limbs) | an[off .. off + clen - 1] */
            size_t old_rlen = rem.len;
            bi_reserve(&rem, old_rlen + clen);
            if (old_rlen > 0U) {
                memmove(rem.d + clen, rem.d, old_rlen * sizeof(uint64_t));
            }
            memcpy(rem.d, an.d + off, clen * sizeof(uint64_t));
            rem.len = old_rlen + clen;
            bi_norm(&rem);

            bi_divmod_barrett_2n1n(q ? &q_chunk : NULL, &rem, &rem, &bn, &inv);

            if (qd && q_chunk.len > 0U) {
                memcpy(qd + off, q_chunk.d, q_chunk.len * sizeof(uint64_t));
            }
        }

        bi_free(&q_chunk);
        if (q) {
            free(q->d);
            q->d = qd;
            q->len = q_cap;
            q->cap = q_cap;
            bi_norm(q);
        }
    }

    if (r) {
        bi_shr_bits(r, &rem, (size_t)shift);
    }

    bi_free(&an);
    bi_free(&bn);
    bi_free(&inv);
    bi_free(&rem);
}

void bi_divmod(bigint_t *q, bigint_t *r, const bigint_t *a, const bigint_t *b)
{
    if (b->len == 0U) {
        fprintf(stderr, "bigint: division by zero\n");
        exit(1);
    }
    int cmp = bi_cmp(a, b);
    if (cmp < 0) {
        if (r) bi_copy(r, a);
        if (q) q->len = 0U;
        return;
    }
    if (cmp == 0) {
        if (q) bi_from_u64(q, 1ULL);
        if (r) r->len = 0U;
        return;
    }
    if (b->len == 1U) {
        bi_divmod_u64(q, r, a, b->d[0]);
        return;
    }
    if (b->len < DIV_FAST_THRESH) {
        bi_divmod_knuth(q, r, a, b);
        return;
    }
    bi_divmod_newton(q, r, a, b);
}

void bi_mod(bigint_t *r, const bigint_t *a, const bigint_t *b)
{
    bi_divmod(NULL, r, a, b);
}

/* ============================================================================
   Built-in Self-Test Suite (Karatsuba vs Schoolbook, Newton vs Knuth D, scale)
   ============================================================================ */

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
static double st_now_ms(void)
{
    static LARGE_INTEGER freq = { { 0, 0 } };
    LARGE_INTEGER cnt;
    if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&cnt);
    return (double)cnt.QuadPart * 1e3 / (double)freq.QuadPart;
}
#else
#include <time.h>
static double st_now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e3 + (double)ts.tv_nsec * 1e-6;
}
#endif

static uint64_t st_rng_state = 20261225ULL;

static uint64_t st_rng_next(void)
{
    st_rng_state ^= st_rng_state >> 12;
    st_rng_state ^= st_rng_state << 25;
    st_rng_state ^= st_rng_state >> 27;
    return st_rng_state * 2685821657736338717ULL;
}

static void st_rand_bi(bigint_t *a, size_t nlimbs)
{
    if (nlimbs == 0U) {
        a->len = 0U;
        return;
    }
    bi_reserve(a, nlimbs);
    for (size_t i = 0U; i < nlimbs; i++) {
        a->d[i] = st_rng_next();
    }
    /* Ensure top limb is non-zero with varied leading-zero counts */
    unsigned drop = (unsigned)(st_rng_next() % 64U);
    a->d[nlimbs - 1U] = (st_rng_next() >> drop) | 1ULL;
    a->len = nlimbs;
    bi_norm(a);
}

/* Reference schoolbook wrapper for cross-checking Karatsuba */
static void bi_mul_schoolbook_ref(bigint_t *r, const bigint_t *a, const bigint_t *b)
{
    if (a->len == 0U || b->len == 0U) {
        r->len = 0U;
        return;
    }
    size_t out_n = a->len + b->len;
    bi_reserve(r, out_n);
    u64_mul_schoolbook(r->d, a->d, a->len, b->d, b->len);
    r->len = out_n;
    bi_norm(r);
}

int bi_run_selftest(void)
{
    int fails = 0;
    double t_start = st_now_ms();
    st_rng_state = 20261225ULL;

    printf("======================================================================\n");
    printf("BIGINT (Pure C11, Base 2^64) SELF-TEST SUITE\n");
    printf("======================================================================\n");

    /* 1. Edge cases: add/sub/shifts/aliasing/u128/divmod corner cases */
    {
        bigint_t a, b, c, q, r, chk;
        bi_init(&a); bi_init(&b); bi_init(&c);
        bi_init(&q); bi_init(&r); bi_init(&chk);

        /* u128 round-trip */
        __uint128_t v128 = ((__uint128_t)0xFEDCBA9876543210ULL << 64) | 0x0123456789ABCDEFULL;
        bi_from_u128(&a, v128);
        if (bi_to_u128(&a) != v128 || bi_bitlen(&a) != 128U) {
            printf("FAIL [edge]: u128 round-trip\n");
            fails++;
        }

        /* Add/Sub/Alias */
        bi_from_u64(&a, UINT64_MAX);
        bi_from_u64(&b, UINT64_MAX);
        bi_add(&a, &a, &b); /* 2^65 - 2 */
        bi_sub(&a, &a, &b); /* back to UINT64_MAX */
        if (bi_cmp(&a, &b) != 0) {
            printf("FAIL [edge]: add/sub aliasing\n");
            fails++;
        }

        /* Bit shifts (0, 1, 63, 64, 65, 130) & in-place aliasing */
        st_rand_bi(&a, 5U);
        bi_copy(&b, &a);
        const size_t shifts[] = { 0U, 1U, 17U, 63U, 64U, 65U, 128U, 193U };
        for (size_t si = 0U; si < sizeof(shifts) / sizeof(shifts[0]); si++) {
            bi_shl_bits(&b, &b, shifts[si]);
            if (bi_bitlen(&b) != bi_bitlen(&a) + shifts[si]) {
                printf("FAIL [edge]: shl bitlen shift=%llu\n", (unsigned long long)shifts[si]);
                fails++;
            }
            bi_shr_bits(&b, &b, shifts[si]);
            if (bi_cmp(&b, &a) != 0) {
                printf("FAIL [edge]: shl/shr round-trip shift=%llu\n", (unsigned long long)shifts[si]);
                fails++;
            }
        }

        /* Exact power-of-2 divisor >= 64 limbs (edge case for Newton-Raphson) */
        bi_from_u64(&b, 1ULL);
        bi_shl_bits(&b, &b, 64U * 80U - 1U); /* b = 2^(5119), 80 limbs normalized */
        st_rand_bi(&a, 160U);
        bi_divmod(&q, &r, &a, &b);
        bi_mul(&chk, &q, &b);
        bi_add(&chk, &chk, &r);
        if (bi_cmp(&chk, &a) != 0 || bi_cmp(&r, &b) >= 0) {
            printf("FAIL [edge]: power-of-2 80-limb Newton division\n");
            fails++;
        }

        /* In-place aliased mul/sqr/mod */
        st_rand_bi(&a, 70U);
        st_rand_bi(&b, 65U);
        bi_copy(&c, &a);
        bi_sqr(&a, &a);
        bi_mul(&chk, &c, &c);
        if (bi_cmp(&a, &chk) != 0) {
            printf("FAIL [edge]: aliased bi_sqr\n");
            fails++;
        }
        bi_mod(&a, &a, &b);
        bi_divmod(&q, &r, &chk, &b);
        if (bi_cmp(&a, &r) != 0) {
            printf("FAIL [edge]: aliased bi_mod\n");
            fails++;
        }

        bi_free(&a); bi_free(&b); bi_free(&c);
        bi_free(&q); bi_free(&r); bi_free(&chk);
    }
    printf("[1] Edge cases & aliasing checks                     : %s\n",
           fails == 0 ? "PASS" : "FAIL");

    /* 2. 600 random trials (1..512 limbs): Karatsuba vs Schoolbook & bi_sqr */
    const int N_TRIALS = 600;
    int mul_fails = 0, sqr_fails = 0;
    double t_mul0 = st_now_ms();
    {
        bigint_t a, b, p_fast, p_ref, s_fast, s_ref;
        bi_init(&a); bi_init(&b);
        bi_init(&p_fast); bi_init(&p_ref);
        bi_init(&s_fast); bi_init(&s_ref);

        for (int t = 0; t < N_TRIALS; t++) {
            size_t na, nb;
            if (t < 100) {
                /* Small sizes around threshold (1..64 limbs) */
                na = 1U + (size_t)(st_rng_next() % 64U);
                nb = 1U + (size_t)(st_rng_next() % 64U);
            } else if (t < 400) {
                /* Medium-large balanced & unbalanced (32..256 limbs) */
                na = 32U + (size_t)(st_rng_next() % 225U);
                nb = 32U + (size_t)(st_rng_next() % 225U);
            } else {
                /* Full range up to 512 limbs (including very unbalanced) */
                na = 1U + (size_t)(st_rng_next() % 512U);
                nb = 1U + (size_t)(st_rng_next() % 512U);
            }
            st_rand_bi(&a, na);
            st_rand_bi(&b, nb);

            bi_mul(&p_fast, &a, &b);
            bi_mul_schoolbook_ref(&p_ref, &a, &b);
            if (bi_cmp(&p_fast, &p_ref) != 0) {
                printf("FAIL [mul #%d]: Karatsuba != schoolbook (na=%llu, nb=%llu)\n",
                       t, (unsigned long long)na, (unsigned long long)nb);
                mul_fails++;
                break;
            }

            bi_sqr(&s_fast, &a);
            bi_mul_schoolbook_ref(&s_ref, &a, &a);
            if (bi_cmp(&s_fast, &s_ref) != 0) {
                printf("FAIL [sqr #%d]: bi_sqr != schoolbook (na=%llu)\n",
                       t, (unsigned long long)na);
                sqr_fails++;
                break;
            }
        }

        bi_free(&a); bi_free(&b);
        bi_free(&p_fast); bi_free(&p_ref);
        bi_free(&s_fast); bi_free(&s_ref);
    }
    double t_mul_ms = st_now_ms() - t_mul0;
    fails += mul_fails + sqr_fails;
    printf("[2] Karatsuba & Sqr vs Schoolbook (%d trials, 1..512L): %s (%.1f ms)\n",
           N_TRIALS, (mul_fails + sqr_fails == 0) ? "PASS" : "FAIL", t_mul_ms);

    /* 3. 600 random division trials (1..512 limbs): Fast Newton vs Knuth D + identity check */
    int div_fails = 0;
    int newton_hits = 0;
    double t_div0 = st_now_ms();
    {
        bigint_t a, b, q_fast, r_fast, q_knuth, r_knuth, chk;
        bi_init(&a); bi_init(&b);
        bi_init(&q_fast); bi_init(&r_fast);
        bi_init(&q_knuth); bi_init(&r_knuth);
        bi_init(&chk);

        for (int t = 0; t < N_TRIALS; t++) {
            size_t nb, na;
            if (t < 100) {
                /* Small divisors (1..63 limbs): 1-limb + Knuth D */
                nb = 1U + (size_t)(st_rng_next() % 63U);
                na = nb + (size_t)(st_rng_next() % 128U);
            } else if (t < 400) {
                /* Remainder-Tree regime: b in [64..256], a in [b..2*b+2] (Newton 1-shot) */
                nb = 64U + (size_t)(st_rng_next() % 193U);
                na = nb + (size_t)(st_rng_next() % (nb + 3U));
                if (na > 512U) na = 512U;
            } else {
                /* Multi-chunk Newton regime: b in [64..160], a in [2*b+1..512] */
                nb = 64U + (size_t)(st_rng_next() % 97U);
                na = 2U * nb + 1U + (size_t)(st_rng_next() % (512U - 2U * nb));
            }

            st_rand_bi(&b, nb);
            st_rand_bi(&a, na);

            bi_divmod(&q_fast, &r_fast, &a, &b);

            /* Verify mathematical identity: a == q*b + r and r < b */
            bi_mul(&chk, &q_fast, &b);
            bi_add(&chk, &chk, &r_fast);
            if (bi_cmp(&chk, &a) != 0 || bi_cmp(&r_fast, &b) >= 0) {
                printf("FAIL [div #%d]: a != q*b+r or r>=b (na=%llu, nb=%llu)\n",
                       t, (unsigned long long)na, (unsigned long long)nb);
                div_fails++;
                break;
            }

            /* Direct cross-check against Knuth Algorithm D when b.len >= 64 and a >= b */
            if (b.len >= DIV_FAST_THRESH && bi_cmp(&a, &b) >= 0) {
                newton_hits++;
                bi_divmod_knuth(&q_knuth, &r_knuth, &a, &b);
                if (bi_cmp(&q_fast, &q_knuth) != 0 || bi_cmp(&r_fast, &r_knuth) != 0) {
                    printf("FAIL [div #%d]: Newton != Knuth D (na=%llu, nb=%llu)\n",
                           t, (unsigned long long)na, (unsigned long long)nb);
                    div_fails++;
                    break;
                }
            }
        }

        bi_free(&a); bi_free(&b);
        bi_free(&q_fast); bi_free(&r_fast);
        bi_free(&q_knuth); bi_free(&r_knuth);
        bi_free(&chk);
    }
    double t_div_ms = st_now_ms() - t_div0;
    fails += div_fails;
    printf("[3] Fast Newton vs Knuth D (%d trials, %d Newton hits): %s (%.1f ms)\n",
           N_TRIALS, newton_hits, div_fails == 0 ? "PASS" : "FAIL", t_div_ms);

    /* 4. Large-scale division checks: 1024-limb & 2500-limb (vs Knuth D) + N=16384 root */
    int big_fails = 0;
    double t_div1024 = 0.0, t_div2500 = 0.0;
    double t_big_mul = 0.0, t_big_sqr = 0.0, t_big_div = 0.0;
    {
        bigint_t a, b, p, q, r, qk, rk, chk;
        bi_init(&a); bi_init(&b); bi_init(&p);
        bi_init(&q); bi_init(&r); bi_init(&qk); bi_init(&rk); bi_init(&chk);

        /* 4a. 1024-limb & 2500-limb Newton vs Knuth D cross-check (both odd & even sizes) */
        const size_t large_b[2] = { 1024U, 2500U };
        const size_t large_a[2] = { 2049U, 5001U };
        double *large_t[2] = { &t_div1024, &t_div2500 };

        for (int li = 0; li < 2; li++) {
            st_rand_bi(&a, large_a[li]);
            st_rand_bi(&b, large_b[li]);

            double t0 = st_now_ms();
            bi_divmod(&q, &r, &a, &b);
            *(large_t[li]) = st_now_ms() - t0;

            bi_mul(&chk, &q, &b);
            bi_add(&chk, &chk, &r);
            bi_divmod_knuth(&qk, &rk, &a, &b);
            if (bi_cmp(&chk, &a) != 0 || bi_cmp(&r, &b) >= 0 ||
                bi_cmp(&q, &qk) != 0 || bi_cmp(&r, &rk) != 0) {
                printf("FAIL [scale]: %llu/%llu Newton vs Knuth D mismatch\n",
                       (unsigned long long)large_a[li], (unsigned long long)large_b[li]);
                big_fails++;
            }
        }

        /* 4b. N=16,384 root scale check (8192x8192 mul, 8192^2 sqr, 16384/8192 div) */
        st_rand_bi(&a, 8192U);
        st_rand_bi(&b, 8192U);

        double t0 = st_now_ms();
        bi_mul(&p, &a, &b);
        t_big_mul = st_now_ms() - t0;

        t0 = st_now_ms();
        bi_sqr(&chk, &b);
        t_big_sqr = st_now_ms() - t0;

        st_rand_bi(&a, 16384U);
        t0 = st_now_ms();
        bi_divmod(&q, &r, &a, &b);
        t_big_div = st_now_ms() - t0;

        bi_mul(&chk, &q, &b);
        bi_add(&chk, &chk, &r);
        if (bi_cmp(&chk, &a) != 0 || bi_cmp(&r, &b) >= 0) {
            printf("FAIL [scale]: 16384/8192 Newton divmod verification failed\n");
            big_fails++;
        }

        bi_free(&a); bi_free(&b); bi_free(&p);
        bi_free(&q); bi_free(&r); bi_free(&qk); bi_free(&rk); bi_free(&chk);
    }
    fails += big_fails;
    printf("[4] Large-scale checks (1024L, 2500L vs Knuth D, N=16384): %s\n",
           big_fails == 0 ? "PASS" : "FAIL");
    printf("    2049/1024 div: %.1f ms | 5001/2500 div: %.1f ms\n", t_div1024, t_div2500);
    printf("    8192x8192 mul: %.1f ms | 8192^2 sqr: %.1f ms | 16384/8192 div: %.1f ms\n",
           t_big_mul, t_big_sqr, t_big_div);

    double total_ms = st_now_ms() - t_start;
    printf("======================================================================\n");
    printf("OVERALL BIGINT SELFTEST: %s (%d failures, total %.1f ms)\n",
           fails == 0 ? "100% PASS" : "FAILED", fails, total_ms);
    printf("======================================================================\n");

    return fails != 0;
}

#ifdef BIGINT_SELFTEST_MAIN
int main(void)
{
    return bi_run_selftest();
}
#endif
