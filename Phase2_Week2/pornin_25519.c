/* Phase2_Week2 - Thomas Pornin (2020), "Optimized Binary GCD for Modular Inversion"
   IACR ePrint 2020/972 (revised with Tim Taubert's k - 1 inner-step fix)
*/

#include "pornin_25519.h"

/* Prime modulus p = 2^255 - 19 */
const u256_t P25519 = {
    { 0xFFFFFFFFFFFFFFEDULL, 0xFFFFFFFFFFFFFFFFULL,
      0xFFFFFFFFFFFFFFFFULL, 0x7FFFFFFFFFFFFFFFULL }
};

/* Precomputed 2^(-510) mod (2^255 - 19) = 361^(-1) mod (2^255 - 19)
   Used by Algorithm 2 (17 outer steps * 30 inner steps = 510 halvings) */
static const u256_t INV_2_510_MOD_P = {
    { 0x4A75B7AAE72E181BULL, 0x9E237502209ED8FFULL,
      0x8F3F1D132595A0F9ULL, 0x093805AC5242A8C6ULL }
};

/* Offset (2^31 - 1) packed into both 32-bit lanes for unpacking (f, g) from uint64_t */
#define FG_OFFSET      0x7FFFFFFFLL
#define FG_PACK_OFFSET 0x7FFFFFFF7FFFFFFFULL

/* ============================================================================
   Constant-time bitmask primitives (branchless, portable C11)
   ============================================================================ */

static inline uint64_t ct_nz_mask(uint64_t x)
{
    return 0ULL - ((x | (0ULL - x)) >> 63);
}

static inline uint64_t ct_eq_mask(uint64_t x, uint64_t y)
{
    return ~ct_nz_mask(x ^ y);
}

static inline uint64_t ct_select_u64(uint64_t a, uint64_t b, uint64_t mask)
{
    return a ^ ((a ^ b) & mask);
}

static inline void ct_select_u256(u256_t *r, const u256_t *a, const u256_t *b, uint64_t mask)
{
    r->v[0] = ct_select_u64(a->v[0], b->v[0], mask);
    r->v[1] = ct_select_u64(a->v[1], b->v[1], mask);
    r->v[2] = ct_select_u64(a->v[2], b->v[2], mask);
    r->v[3] = ct_select_u64(a->v[3], b->v[3], mask);
}

static inline void ct_cswap_u256(u256_t *a, u256_t *b, uint64_t mask)
{
    uint64_t d0 = (a->v[0] ^ b->v[0]) & mask;
    uint64_t d1 = (a->v[1] ^ b->v[1]) & mask;
    uint64_t d2 = (a->v[2] ^ b->v[2]) & mask;
    uint64_t d3 = (a->v[3] ^ b->v[3]) & mask;
    a->v[0] ^= d0; b->v[0] ^= d0;
    a->v[1] ^= d1; b->v[1] ^= d1;
    a->v[2] ^= d2; b->v[2] ^= d2;
    a->v[3] ^= d3; b->v[3] ^= d3;
}

/* ============================================================================
   Basic 256-bit and GF(2^255 - 19) field arithmetic
   ============================================================================ */

u256_t u256_from_u64(uint64_t x)
{
    u256_t r = { { x, 0ULL, 0ULL, 0ULL } };
    return r;
}

int u256_is_zero(const u256_t *a)
{
    return (a->v[0] | a->v[1] | a->v[2] | a->v[3]) == 0ULL;
}

int u256_equal(const u256_t *a, const u256_t *b)
{
    uint64_t diff = (a->v[0] ^ b->v[0]) | (a->v[1] ^ b->v[1]) |
                    (a->v[2] ^ b->v[2]) | (a->v[3] ^ b->v[3]);
    return diff == 0ULL;
}

int u256_bitlen(const u256_t *a)
{
    if (a->v[3] != 0ULL) return 256 - __builtin_clzll(a->v[3]);
    if (a->v[2] != 0ULL) return 192 - __builtin_clzll(a->v[2]);
    if (a->v[1] != 0ULL) return 128 - __builtin_clzll(a->v[1]);
    if (a->v[0] != 0ULL) return  64 - __builtin_clzll(a->v[0]);
    return 0;
}

/* Canonical reduction of a 255-bit value r in [0, 2^255 - 1] to [0, p - 1] */
static inline void fe25519_canon_255(u256_t *r)
{
    /* r >= 2^255 - 19  <=>  r + 19 >= 2^255  <=>  bit 63 of (r + 19).v[3] is 1 */
    __uint128_t acc = (__uint128_t)r->v[0] + 19ULL;
    uint64_t t0 = (uint64_t)acc; acc >>= 64;
    acc += r->v[1];
    uint64_t t1 = (uint64_t)acc; acc >>= 64;
    acc += r->v[2];
    uint64_t t2 = (uint64_t)acc; acc >>= 64;
    acc += r->v[3];
    uint64_t t3 = (uint64_t)acc;

    uint64_t ge_p = 0ULL - (t3 >> 63);
    t3 &= 0x7FFFFFFFFFFFFFFFULL;

    r->v[0] = ct_select_u64(r->v[0], t0, ge_p);
    r->v[1] = ct_select_u64(r->v[1], t1, ge_p);
    r->v[2] = ct_select_u64(r->v[2], t2, ge_p);
    r->v[3] = ct_select_u64(r->v[3], t3, ge_p);
}

void fe25519_reduce(u256_t *r, const u256_t *a)
{
    uint64_t hi = a->v[3] >> 63;
    uint64_t v3 = a->v[3] & 0x7FFFFFFFFFFFFFFFULL;

    __uint128_t acc = (__uint128_t)a->v[0] + hi * 19ULL;
    uint64_t v0 = (uint64_t)acc; acc >>= 64;
    acc += a->v[1];
    uint64_t v1 = (uint64_t)acc; acc >>= 64;
    acc += a->v[2];
    uint64_t v2 = (uint64_t)acc; acc >>= 64;
    acc += v3;
    v3 = (uint64_t)acc;

    uint64_t hi2 = v3 >> 63;
    v3 &= 0x7FFFFFFFFFFFFFFFULL;

    acc = (__uint128_t)v0 + hi2 * 19ULL;
    r->v[0] = (uint64_t)acc; acc >>= 64;
    acc += v1;
    r->v[1] = (uint64_t)acc; acc >>= 64;
    acc += v2;
    r->v[2] = (uint64_t)acc; acc >>= 64;
    acc += v3;
    r->v[3] = (uint64_t)acc;

    fe25519_canon_255(r);
}

void fe25519_add(u256_t *r, const u256_t *a, const u256_t *b)
{
    __uint128_t acc = (__uint128_t)a->v[0] + b->v[0];
    uint64_t s0 = (uint64_t)acc; acc >>= 64;
    acc += (__uint128_t)a->v[1] + b->v[1];
    uint64_t s1 = (uint64_t)acc; acc >>= 64;
    acc += (__uint128_t)a->v[2] + b->v[2];
    uint64_t s2 = (uint64_t)acc; acc >>= 64;
    acc += (__uint128_t)a->v[3] + b->v[3];
    uint64_t s3 = (uint64_t)acc;

    u256_t tmp = { { s0, s1, s2, s3 } };
    fe25519_reduce(r, &tmp);
}

/* Constant-time (a - b) mod p for canonical a, b in [0, p - 1] */
void fe25519_sub(u256_t *r, const u256_t *a, const u256_t *b)
{
    __uint128_t diff = (__uint128_t)a->v[0] - b->v[0];
    uint64_t d0 = (uint64_t)diff;
    uint64_t borrow = (uint64_t)(diff >> 127);

    diff = (__uint128_t)a->v[1] - b->v[1] - borrow;
    uint64_t d1 = (uint64_t)diff;
    borrow = (uint64_t)(diff >> 127);

    diff = (__uint128_t)a->v[2] - b->v[2] - borrow;
    uint64_t d2 = (uint64_t)diff;
    borrow = (uint64_t)(diff >> 127);

    diff = (__uint128_t)a->v[3] - b->v[3] - borrow;
    uint64_t d3 = (uint64_t)diff;
    borrow = (uint64_t)(diff >> 127);

    uint64_t mask = 0ULL - borrow;
    __uint128_t acc = (__uint128_t)d0 + (P25519.v[0] & mask);
    r->v[0] = (uint64_t)acc; acc >>= 64;
    acc += (__uint128_t)d1 + (P25519.v[1] & mask);
    r->v[1] = (uint64_t)acc; acc >>= 64;
    acc += (__uint128_t)d2 + (P25519.v[2] & mask);
    r->v[2] = (uint64_t)acc; acc >>= 64;
    acc += (__uint128_t)d3 + (P25519.v[3] & mask);
    r->v[3] = (uint64_t)acc;
}

/* Reduce 512-bit product t[0..7] modulo p = 2^255 - 19 (using 2^256 == 38 mod p) */
static inline void fe25519_reduce_512(u256_t *r, const uint64_t t[8])
{
    __uint128_t acc;

    acc = (__uint128_t)t[0] + (__uint128_t)t[4] * 38ULL;
    uint64_t s0 = (uint64_t)acc; acc >>= 64;
    acc += (__uint128_t)t[1] + (__uint128_t)t[5] * 38ULL;
    uint64_t s1 = (uint64_t)acc; acc >>= 64;
    acc += (__uint128_t)t[2] + (__uint128_t)t[6] * 38ULL;
    uint64_t s2 = (uint64_t)acc; acc >>= 64;
    acc += (__uint128_t)t[3] + (__uint128_t)t[7] * 38ULL;
    uint64_t s3 = (uint64_t)acc;
    uint64_t s4 = (uint64_t)(acc >> 64);

    /* Fold bits >= 255: 2^255 == 19 (mod p) */
    uint64_t hi = (s4 << 1) | (s3 >> 63);
    s3 &= 0x7FFFFFFFFFFFFFFFULL;

    acc = (__uint128_t)s0 + (__uint128_t)hi * 19ULL;
    s0 = (uint64_t)acc; acc >>= 64;
    acc += s1;
    s1 = (uint64_t)acc; acc >>= 64;
    acc += s2;
    s2 = (uint64_t)acc; acc >>= 64;
    acc += s3;
    s3 = (uint64_t)acc;

    uint64_t hi2 = s3 >> 63;
    s3 &= 0x7FFFFFFFFFFFFFFFULL;

    acc = (__uint128_t)s0 + hi2 * 19ULL;
    r->v[0] = (uint64_t)acc; acc >>= 64;
    acc += s1;
    r->v[1] = (uint64_t)acc; acc >>= 64;
    acc += s2;
    r->v[2] = (uint64_t)acc; acc >>= 64;
    acc += s3;
    r->v[3] = (uint64_t)acc;

    fe25519_canon_255(r);
}

void fe25519_mul(u256_t *r, const u256_t *a, const u256_t *b)
{
    uint64_t t[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };

    for (int i = 0; i < 4; i++) {
        __uint128_t carry = 0;
        for (int j = 0; j < 4; j++) {
            __uint128_t prod = (__uint128_t)a->v[i] * b->v[j] + t[i + j] + carry;
            t[i + j] = (uint64_t)prod;
            carry = prod >> 64;
        }
        t[i + 4] = (uint64_t)carry;
    }

    fe25519_reduce_512(r, t);
}

void fe25519_sqr(u256_t *r, const u256_t *a)
{
    uint64_t a0 = a->v[0], a1 = a->v[1], a2 = a->v[2], a3 = a->v[3];
    uint64_t t[8];
    __uint128_t acc, p;

    /* Off-diagonal products (will be doubled) */
    __uint128_t p01 = (__uint128_t)a0 * a1;
    __uint128_t p02 = (__uint128_t)a0 * a2;
    __uint128_t p03 = (__uint128_t)a0 * a3;
    __uint128_t p12 = (__uint128_t)a1 * a2;
    __uint128_t p13 = (__uint128_t)a1 * a3;
    __uint128_t p23 = (__uint128_t)a2 * a3;

    /* Accumulate off-diagonal products into c[0..5] (representing limbs 1..6) */
    uint64_t c[6];
    acc = p01;
    c[0] = (uint64_t)acc; acc >>= 64;
    acc += p02;
    c[1] = (uint64_t)acc; acc >>= 64;
    acc += (uint64_t)p03;
    acc += (uint64_t)p12;
    c[2] = (uint64_t)acc;
    acc = (acc >> 64) + (p03 >> 64) + (p12 >> 64);
    acc += p13;
    c[3] = (uint64_t)acc; acc >>= 64;
    acc += p23;
    c[4] = (uint64_t)acc; acc >>= 64;
    c[5] = (uint64_t)acc;

    /* Shift left by 1 (multiply off-diagonals by 2) */
    uint64_t d1 = c[0] << 1;
    uint64_t d2 = (c[1] << 1) | (c[0] >> 63);
    uint64_t d3 = (c[2] << 1) | (c[1] >> 63);
    uint64_t d4 = (c[3] << 1) | (c[2] >> 63);
    uint64_t d5 = (c[4] << 1) | (c[3] >> 63);
    uint64_t d6 = (c[5] << 1) | (c[4] >> 63);
    uint64_t d7 = c[5] >> 63;

    /* Add diagonal squares a_i^2 */
    p = (__uint128_t)a0 * a0;
    t[0] = (uint64_t)p;
    acc = (p >> 64) + d1;
    t[1] = (uint64_t)acc; acc >>= 64;

    p = (__uint128_t)a1 * a1;
    acc += (uint64_t)p;
    acc += d2;
    t[2] = (uint64_t)acc;
    acc = (acc >> 64) + (p >> 64) + d3;
    t[3] = (uint64_t)acc; acc >>= 64;

    p = (__uint128_t)a2 * a2;
    acc += (uint64_t)p;
    acc += d4;
    t[4] = (uint64_t)acc;
    acc = (acc >> 64) + (p >> 64) + d5;
    t[5] = (uint64_t)acc; acc >>= 64;

    p = (__uint128_t)a3 * a3;
    acc += (uint64_t)p;
    acc += d6;
    t[6] = (uint64_t)acc;
    acc = (acc >> 64) + (p >> 64) + d7;
    t[7] = (uint64_t)acc;

    fe25519_reduce_512(r, t);
}

/* ============================================================================
   Algorithm 0: Fermat's Little Theorem (y^(p-2) mod p, Curve25519 addition chain)
   254 squarings + 11 multiplications
   ============================================================================ */

static inline void fe25519_sqr_n(u256_t *r, const u256_t *a, int n)
{
    fe25519_sqr(r, a);
    for (int i = 1; i < n; i++) {
        fe25519_sqr(r, r);
    }
}

void modinv_flt_25519(u256_t *out, const u256_t *y)
{
    u256_t z, z2, z9, z11, t0, t1, t2, t3, t4;

    fe25519_reduce(&z, y);

    fe25519_sqr(&z2, &z);              /* y^2 */
    fe25519_sqr_n(&t0, &z2, 2);        /* y^8 */
    fe25519_mul(&z9, &t0, &z);         /* y^9 */
    fe25519_mul(&z11, &z9, &z2);       /* y^11 */
    fe25519_sqr(&t0, &z11);            /* y^22 */
    fe25519_mul(&t0, &t0, &z9);        /* y^(2^5 - 1) */

    fe25519_sqr_n(&t1, &t0, 5);
    fe25519_mul(&t1, &t1, &t0);        /* y^(2^10 - 1) */

    fe25519_sqr_n(&t2, &t1, 10);
    fe25519_mul(&t2, &t2, &t1);        /* y^(2^20 - 1) */

    fe25519_sqr_n(&t3, &t2, 20);
    fe25519_mul(&t3, &t3, &t2);        /* y^(2^40 - 1) */

    fe25519_sqr_n(&t2, &t3, 10);
    fe25519_mul(&t2, &t2, &t1);        /* y^(2^50 - 1) */

    fe25519_sqr_n(&t3, &t2, 50);
    fe25519_mul(&t3, &t3, &t2);        /* y^(2^100 - 1) */

    fe25519_sqr_n(&t4, &t3, 100);
    fe25519_mul(&t4, &t4, &t3);        /* y^(2^200 - 1) */

    fe25519_sqr_n(&t3, &t4, 50);
    fe25519_mul(&t3, &t3, &t2);        /* y^(2^250 - 1) */

    fe25519_sqr_n(&t3, &t3, 5);
    fe25519_mul(out, &t3, &z11);       /* y^(2^255 - 21) = y^(p - 2) */
}

/* ============================================================================
   Algorithm 1: Classic Constant-Time Extended Binary GCD (fixed 509 steps)
   ============================================================================ */

/* Returns ~0ULL if a < b, else 0ULL (unsigned 256-bit comparison) */
static inline uint64_t u256_lt_mask(const u256_t *a, const u256_t *b)
{
    __uint128_t diff = (__uint128_t)a->v[0] - b->v[0];
    uint64_t borrow = (uint64_t)(diff >> 127);

    diff = (__uint128_t)a->v[1] - b->v[1] - borrow;
    borrow = (uint64_t)(diff >> 127);

    diff = (__uint128_t)a->v[2] - b->v[2] - borrow;
    borrow = (uint64_t)(diff >> 127);

    diff = (__uint128_t)a->v[3] - b->v[3] - borrow;
    borrow = (uint64_t)(diff >> 127);

    return 0ULL - borrow;
}

static inline void u256_sub_raw(u256_t *r, const u256_t *a, const u256_t *b)
{
    __uint128_t diff = (__uint128_t)a->v[0] - b->v[0];
    r->v[0] = (uint64_t)diff;
    uint64_t borrow = (uint64_t)(diff >> 127);

    diff = (__uint128_t)a->v[1] - b->v[1] - borrow;
    r->v[1] = (uint64_t)diff;
    borrow = (uint64_t)(diff >> 127);

    diff = (__uint128_t)a->v[2] - b->v[2] - borrow;
    r->v[2] = (uint64_t)diff;
    borrow = (uint64_t)(diff >> 127);

    diff = (__uint128_t)a->v[3] - b->v[3] - borrow;
    r->v[3] = (uint64_t)diff;
}

static inline void u256_rshift1(u256_t *a)
{
    a->v[0] = (a->v[0] >> 1) | (a->v[1] << 63);
    a->v[1] = (a->v[1] >> 1) | (a->v[2] << 63);
    a->v[2] = (a->v[2] >> 1) | (a->v[3] << 63);
    a->v[3] = (a->v[3] >> 1);
}

/* Constant-time u <- (u / 2) mod p, for u in [0, p - 1] */
static inline void fe25519_halve(u256_t *u)
{
    uint64_t odd = 0ULL - (u->v[0] & 1ULL);
    __uint128_t acc = (__uint128_t)u->v[0] + (P25519.v[0] & odd);
    uint64_t s0 = (uint64_t)acc; acc >>= 64;
    acc += (__uint128_t)u->v[1] + (P25519.v[1] & odd);
    uint64_t s1 = (uint64_t)acc; acc >>= 64;
    acc += (__uint128_t)u->v[2] + (P25519.v[2] & odd);
    uint64_t s2 = (uint64_t)acc; acc >>= 64;
    acc += (__uint128_t)u->v[3] + (P25519.v[3] & odd);
    uint64_t s3 = (uint64_t)acc;
    uint64_t s4 = (uint64_t)(acc >> 64);

    u->v[0] = (s0 >> 1) | (s1 << 63);
    u->v[1] = (s1 >> 1) | (s2 << 63);
    u->v[2] = (s2 >> 1) | (s3 << 63);
    u->v[3] = (s3 >> 1) | (s4 << 63);
}

void modinv_classic_ebgcd_25519(u256_t *out, const u256_t *y)
{
    u256_t a, b, u, v;
    fe25519_reduce(&a, y);
    b = P25519;
    u = u256_from_u64(1ULL);
    v = u256_from_u64(0ULL);

    /* 2 * 255 - 1 = 509 constant-time iterations */
    for (int i = 0; i < 509; i++) {
        uint64_t a_odd = 0ULL - (a.v[0] & 1ULL);
        uint64_t a_lt_b = u256_lt_mask(&a, &b);
        uint64_t swap_m = a_odd & a_lt_b;

        ct_cswap_u256(&a, &b, swap_m);
        ct_cswap_u256(&u, &v, swap_m);

        u256_t a_sub, u_sub;
        u256_sub_raw(&a_sub, &a, &b);
        fe25519_sub(&u_sub, &u, &v);

        ct_select_u256(&a, &a, &a_sub, a_odd);
        ct_select_u256(&u, &u, &u_sub, a_odd);

        u256_rshift1(&a);
        fe25519_halve(&u);
    }

    *out = v;
}

/* ============================================================================
   Algorithm 2: Pornin (2020) Optimized Constant-Time Binary GCD (k = 31)
   - 2k = 62-bit approximation extracted via __builtin_clzll (branchless)
   - k - 1 = 30 inner steps per outer iteration (Tim Taubert fix)
   - Packed update factors (f0, g0) and (f1, g1) unpacked with offset (2^31 - 1)
   - 17 outer iterations (17 * 30 = 510 >= 509), initialized with u = 2^(-510) mod p
   ============================================================================ */

/* Constant-time extraction of 62-bit approximations (xa, xb) from 255-bit (a, b) */
static inline void pornin_extract_approx_255(const u256_t *a, const u256_t *b,
                                             uint64_t *xa_out, uint64_t *xb_out)
{
    uint64_t c0 = a->v[0] | b->v[0];
    uint64_t c1 = a->v[1] | b->v[1];
    uint64_t c2 = a->v[2] | b->v[2];
    uint64_t c3 = a->v[3] | b->v[3];

    /* Select highest non-zero limb pair (hi, lo) in constant time */
    uint64_t c_hi = c0;
    uint64_t a_hi = a->v[0], a_lo = 0ULL;
    uint64_t b_hi = b->v[0], b_lo = 0ULL;

    uint64_t m1 = ct_nz_mask(c1);
    c_hi = ct_select_u64(c_hi, c1, m1);
    a_lo = ct_select_u64(a_lo, a->v[0], m1);
    a_hi = ct_select_u64(a_hi, a->v[1], m1);
    b_lo = ct_select_u64(b_lo, b->v[0], m1);
    b_hi = ct_select_u64(b_hi, b->v[1], m1);

    uint64_t m2 = ct_nz_mask(c2);
    c_hi = ct_select_u64(c_hi, c2, m2);
    a_lo = ct_select_u64(a_lo, a->v[1], m2);
    a_hi = ct_select_u64(a_hi, a->v[2], m2);
    b_lo = ct_select_u64(b_lo, b->v[1], m2);
    b_hi = ct_select_u64(b_hi, b->v[2], m2);

    uint64_t m3 = ct_nz_mask(c3);
    c_hi = ct_select_u64(c_hi, c3, m3);
    a_lo = ct_select_u64(a_lo, a->v[2], m3);
    a_hi = ct_select_u64(a_hi, a->v[3], m3);
    b_lo = ct_select_u64(b_lo, b->v[2], m3);
    b_hi = ct_select_u64(b_hi, b->v[3], m3);

    /* Use approximation iff max(bitlen(a), bitlen(b)) > 62 */
    uint64_t use_big = ct_nz_mask((c1 | c2 | c3) | (c0 >> 62));

    /* c_hi | 1ULL avoids __builtin_clzll(0) UB while preserving exact clz for all c_hi != 0 */
    int lz = __builtin_clzll(c_hi | 1ULL);
    unsigned shift = (unsigned)(97 - lz); /* in [34, 97], extracts top 31 bits */

    uint64_t top31_a = (uint64_t)((((__uint128_t)a_hi << 64) | a_lo) >> shift);
    uint64_t top31_b = (uint64_t)((((__uint128_t)b_hi << 64) | b_lo) >> shift);

    uint64_t xa_big = (top31_a << 31) | (a->v[0] & 0x7FFFFFFFULL);
    uint64_t xb_big = (top31_b << 31) | (b->v[0] & 0x7FFFFFFFULL);

    *xa_out = ct_select_u64(a->v[0], xa_big, use_big);
    *xb_out = ct_select_u64(b->v[0], xb_big, use_big);
}

/* Inner loop: runs `nsteps` binary GCD steps on 62-bit (xa, xb) and returns
   packed update factors fg0 = f0 + g0*2^32, fg1 = f1 + g1*2^32 (mod 2^64) */
static inline void pornin_inner_loop(uint64_t xa, uint64_t xb, int nsteps,
                                     uint64_t *fg0_out, uint64_t *fg1_out)
{
    uint64_t fg0 = 1ULL;
    uint64_t fg1 = 1ULL << 32;

    for (int j = 0; j < nsteps; j++) {
        uint64_t a_odd = 0ULL - (xa & 1ULL);
        /* xa, xb < 2^62 < 2^63, so bit 63 of (xa - xb) is 1 iff xa < xb */
        uint64_t a_lt_b = 0ULL - ((xa - xb) >> 63);
        uint64_t swap_m = a_odd & a_lt_b;

        uint64_t dx = (xa ^ xb) & swap_m;
        xa ^= dx;
        xb ^= dx;

        uint64_t dfg = (fg0 ^ fg1) & swap_m;
        fg0 ^= dfg;
        fg1 ^= dfg;

        xa  -= xb  & a_odd;
        fg0 -= fg1 & a_odd;

        xa  >>= 1;
        fg1 <<= 1;
    }

    *fg0_out = fg0;
    *fg1_out = fg1;
}

/* Unpack signed (f, g) in [-(2^31 - 1), +(2^31 - 1)] using offset (2^31 - 1) */
static inline void pornin_unpack_fg(uint64_t fg, int64_t *f_out, int64_t *g_out)
{
    uint64_t biased = fg + FG_PACK_OFFSET;
    *f_out = (int64_t)(biased & 0xFFFFFFFFULL) - FG_OFFSET;
    *g_out = (int64_t)(biased >> 32) - FG_OFFSET;
}

/* Compute out = |(a * f + b * g) / 2^30| where a, b in [0, 2^255 - 1] and |f| + |g| <= 2^30.
   Division by 2^30 is exact. Returns ~0ULL if signed result was negative (negated in-place),
   else 0ULL. */
static inline uint64_t pornin_lincomb_ab_div30(u256_t *out,
                                               const u256_t *a, const u256_t *b,
                                               int64_t f, int64_t g)
{
    __int128_t acc;

    acc = (__int128_t)(__uint128_t)a->v[0] * f + (__int128_t)(__uint128_t)b->v[0] * g;
    uint64_t t0 = (uint64_t)acc;
    acc >>= 64;

    acc += (__int128_t)(__uint128_t)a->v[1] * f + (__int128_t)(__uint128_t)b->v[1] * g;
    uint64_t t1 = (uint64_t)acc;
    acc >>= 64;

    acc += (__int128_t)(__uint128_t)a->v[2] * f + (__int128_t)(__uint128_t)b->v[2] * g;
    uint64_t t2 = (uint64_t)acc;
    acc >>= 64;

    acc += (__int128_t)(__uint128_t)a->v[3] * f + (__int128_t)(__uint128_t)b->v[3] * g;
    uint64_t t3 = (uint64_t)acc;
    uint64_t t4 = (uint64_t)(acc >> 64);

    /* Exact arithmetic shift right by 30 bits -> signed 256-bit in (-2^255, 2^255) */
    uint64_t r0 = (t0 >> 30) | (t1 << 34);
    uint64_t r1 = (t1 >> 30) | (t2 << 34);
    uint64_t r2 = (t2 >> 30) | (t3 << 34);
    uint64_t r3 = (t3 >> 30) | (t4 << 34);

    uint64_t neg = 0ULL - (r3 >> 63);

    /* Constant-time conditional two's complement negation */
    __uint128_t c = neg & 1ULL;
    c += (r0 ^ neg); out->v[0] = (uint64_t)c; c >>= 64;
    c += (r1 ^ neg); out->v[1] = (uint64_t)c; c >>= 64;
    c += (r2 ^ neg); out->v[2] = (uint64_t)c; c >>= 64;
    c += (r3 ^ neg); out->v[3] = (uint64_t)c;

    return neg;
}

/* Compute out = (u * f + v * g) mod p in constant time, for canonical u, v in [0, p - 1]
   and signed |f| + |g| <= 2^30. */
static inline void pornin_lincomb_uv_mod_p(u256_t *out,
                                           const u256_t *u, const u256_t *v,
                                           int64_t f, int64_t g)
{
    /* Split signed f, g into sign mask and non-negative magnitude */
    uint64_t f_neg = 0ULL - ((uint64_t)f >> 63);
    uint64_t f_abs = ((uint64_t)f ^ f_neg) - f_neg;

    uint64_t g_neg = 0ULL - ((uint64_t)g >> 63);
    uint64_t g_abs = ((uint64_t)g ^ g_neg) - g_neg;

    /* If f < 0 use p - u (note p - 0 = p == 0 mod p and p < 2^255); same for g < 0 */
    u256_t u_neg, v_neg, u_eff, v_eff;
    u256_sub_raw(&u_neg, &P25519, u);
    u256_sub_raw(&v_neg, &P25519, v);
    ct_select_u256(&u_eff, u, &u_neg, f_neg);
    ct_select_u256(&v_eff, v, &v_neg, g_neg);

    /* Accumulate non-negative T = u_eff * f_abs + v_eff * g_abs (< 2^285) */
    __uint128_t acc;
    acc = (__uint128_t)u_eff.v[0] * f_abs + (__uint128_t)v_eff.v[0] * g_abs;
    uint64_t t0 = (uint64_t)acc; acc >>= 64;
    acc += (__uint128_t)u_eff.v[1] * f_abs + (__uint128_t)v_eff.v[1] * g_abs;
    uint64_t t1 = (uint64_t)acc; acc >>= 64;
    acc += (__uint128_t)u_eff.v[2] * f_abs + (__uint128_t)v_eff.v[2] * g_abs;
    uint64_t t2 = (uint64_t)acc; acc >>= 64;
    acc += (__uint128_t)u_eff.v[3] * f_abs + (__uint128_t)v_eff.v[3] * g_abs;
    uint64_t t3 = (uint64_t)acc;
    uint64_t t4 = (uint64_t)(acc >> 64);

    /* Fold bits >= 255 using 2^255 == 19 (mod p) */
    uint64_t hi = (t4 << 1) | (t3 >> 63);
    t3 &= 0x7FFFFFFFFFFFFFFFULL;

    acc = (__uint128_t)t0 + (__uint128_t)hi * 19ULL;
    t0 = (uint64_t)acc; acc >>= 64;
    acc += t1;
    t1 = (uint64_t)acc; acc >>= 64;
    acc += t2;
    t2 = (uint64_t)acc; acc >>= 64;
    acc += t3;
    t3 = (uint64_t)acc;

    uint64_t hi2 = t3 >> 63;
    t3 &= 0x7FFFFFFFFFFFFFFFULL;

    acc = (__uint128_t)t0 + hi2 * 19ULL;
    out->v[0] = (uint64_t)acc; acc >>= 64;
    acc += t1;
    out->v[1] = (uint64_t)acc; acc >>= 64;
    acc += t2;
    out->v[2] = (uint64_t)acc; acc >>= 64;
    acc += t3;
    out->v[3] = (uint64_t)acc;

    fe25519_canon_255(out);
}

static inline int64_t ct_cond_neg_i64(int64_t x, uint64_t mask)
{
    return (int64_t)(((uint64_t)x ^ mask) - mask);
}

void modinv_pornin_25519(u256_t *out, const u256_t *y)
{
    u256_t a, b, u, v;
    fe25519_reduce(&a, y);
    b = P25519;
    u = INV_2_510_MOD_P;
    v = u256_from_u64(0ULL);

    /* First 16 outer iterations (16 * 30 = 480 steps) */
    for (int outer = 0; outer < PORNIN_25519_OUTER_STEPS - 1; outer++) {
        uint64_t xa, xb, fg0, fg1;
        int64_t f0, g0, f1, g1;

        pornin_extract_approx_255(&a, &b, &xa, &xb);
        pornin_inner_loop(xa, xb, PORNIN_25519_INNER_STEPS, &fg0, &fg1);
        pornin_unpack_fg(fg0, &f0, &g0);
        pornin_unpack_fg(fg1, &f1, &g1);

        u256_t a_next, b_next, u_next, v_next;
        uint64_t a_neg = pornin_lincomb_ab_div30(&a_next, &a, &b, f0, g0);
        uint64_t b_neg = pornin_lincomb_ab_div30(&b_next, &a, &b, f1, g1);

        f0 = ct_cond_neg_i64(f0, a_neg);
        g0 = ct_cond_neg_i64(g0, a_neg);
        f1 = ct_cond_neg_i64(f1, b_neg);
        g1 = ct_cond_neg_i64(g1, b_neg);

        pornin_lincomb_uv_mod_p(&u_next, &u, &v, f0, g0);
        pornin_lincomb_uv_mod_p(&v_next, &u, &v, f1, g1);

        a = a_next;
        b = b_next;
        u = u_next;
        v = v_next;
    }

    /* Final (17th) outer iteration: len(a) + len(b) <= 30 <= 62 (exact for y != 0;
       for y == 0, a == 0 so xa == 0 and v stays 0). Only need final v. */
    {
        uint64_t xa, xb, fg0, fg1;
        int64_t f1, g1;

        pornin_extract_approx_255(&a, &b, &xa, &xb);
        pornin_inner_loop(xa, xb, PORNIN_25519_INNER_STEPS, &fg0, &fg1);
        pornin_unpack_fg(fg1, &f1, &g1);

        pornin_lincomb_uv_mod_p(out, &u, &v, f1, g1);
    }
}

void modinv_pornin_25519_trace(u256_t *out, const u256_t *y,
                               pornin_proof_step_t steps_out[PORNIN_25519_OUTER_STEPS])
{
    u256_t a, b, u, v;
    fe25519_reduce(&a, y);
    b = P25519;
    u = INV_2_510_MOD_P;
    v = u256_from_u64(0ULL);

    for (int outer = 0; outer < PORNIN_25519_OUTER_STEPS; outer++) {
        int len_a_pre = u256_bitlen(&a);
        int len_b_pre = u256_bitlen(&b);
        int sum_pre = len_a_pre + len_b_pre;
        int active = !u256_is_zero(&a);

        uint64_t xa, xb, fg0, fg1;
        int64_t f0, g0, f1, g1;

        pornin_extract_approx_255(&a, &b, &xa, &xb);
        pornin_inner_loop(xa, xb, PORNIN_25519_INNER_STEPS, &fg0, &fg1);
        pornin_unpack_fg(fg0, &f0, &g0);
        pornin_unpack_fg(fg1, &f1, &g1);

        u256_t a_next, b_next, u_next, v_next;
        uint64_t a_neg = pornin_lincomb_ab_div30(&a_next, &a, &b, f0, g0);
        uint64_t b_neg = pornin_lincomb_ab_div30(&b_next, &a, &b, f1, g1);

        f0 = ct_cond_neg_i64(f0, a_neg);
        g0 = ct_cond_neg_i64(g0, a_neg);
        f1 = ct_cond_neg_i64(f1, b_neg);
        g1 = ct_cond_neg_i64(g1, b_neg);

        pornin_lincomb_uv_mod_p(&u_next, &u, &v, f0, g0);
        pornin_lincomb_uv_mod_p(&v_next, &u, &v, f1, g1);

        a = a_next;
        b = b_next;
        u = u_next;
        v = v_next;

        if (steps_out) {
            int len_a_post = u256_bitlen(&a);
            int len_b_post = u256_bitlen(&b);
            int sum_post = len_a_post + len_b_post;
            int reduction = sum_pre - sum_post;
            int done_now = u256_is_zero(&a);

            steps_out[outer].outer_iter   = outer + 1;
            steps_out[outer].len_a_before = len_a_pre;
            steps_out[outer].len_b_before = len_b_pre;
            steps_out[outer].sum_before   = sum_pre;
            steps_out[outer].len_a_after  = len_a_post;
            steps_out[outer].len_b_after  = len_b_post;
            steps_out[outer].sum_after    = sum_post;
            steps_out[outer].reduction    = reduction;
            steps_out[outer].active       = active;
            steps_out[outer].bound_ok     = (done_now || reduction >= PORNIN_25519_INNER_STEPS) ? 1 : 0;
        }
    }

    *out = v;
}

/* ============================================================================
   General Odd 64-bit Modular Inversion using Pornin Algorithm 2
   - k = 20 (2k = 40 < 64 genuinely triggers 40-bit approximation)
   - k - 1 = 19 inner steps per outer iteration, 7 outer iterations (133 >= 127)
   - Works for ANY odd uint64_t m >= 3 (prime or composite); returns 0 if gcd(y, m) != 1
   ============================================================================ */

/* Compute ((u * f + v * g) / 2^19) mod m for u, v in [0, m - 1], |f| + |g| <= 2^19,
   odd modulus m >= 3, and neg_minv19 = (-m^-1) mod 2^19. */
static inline uint64_t pornin_u64_lincomb_div19(uint64_t u, uint64_t v,
                                                int64_t f, int64_t g,
                                                uint64_t m, uint64_t neg_minv19)
{
    uint64_t f_neg = 0ULL - ((uint64_t)f >> 63);
    uint64_t f_abs = ((uint64_t)f ^ f_neg) - f_neg;

    uint64_t g_neg = 0ULL - ((uint64_t)g >> 63);
    uint64_t g_abs = ((uint64_t)g ^ g_neg) - g_neg;

    /* Negate u, v modulo m (keeping 0 -> 0 so values stay in [0, m - 1]) */
    uint64_t u_neg_val = ct_select_u64(0ULL, m - u, ct_nz_mask(u));
    uint64_t v_neg_val = ct_select_u64(0ULL, m - v, ct_nz_mask(v));
    uint64_t u_eff = ct_select_u64(u, u_neg_val, f_neg);
    uint64_t v_eff = ct_select_u64(v, v_neg_val, g_neg);

    __uint128_t sum = (__uint128_t)u_eff * f_abs + (__uint128_t)v_eff * g_abs;
    uint64_t x = (uint64_t)(sum % (__uint128_t)m);

    /* Montgomery-style exact division by 2^19 mod m:
       q = (x * (-m^-1)) mod 2^19  =>  (x + q * m) is divisible by 2^19 and < 2^19 * m */
    uint64_t q = (x * neg_minv19) & 0x7FFFFULL;
    return (uint64_t)(((__uint128_t)x + (__uint128_t)q * m) >> 19);
}

uint64_t pornin_modinv_u64(uint64_t y, uint64_t m)
{
    if (m < 3ULL || (m & 1ULL) == 0ULL) {
        return 0ULL;
    }

    /* Compute neg_minv19 = (-m^-1) mod 2^19 via 4 Newton-Raphson steps mod 2^32 */
    uint32_t m0 = (uint32_t)m;
    uint32_t minv = m0;
    minv *= 2U - m0 * minv;
    minv *= 2U - m0 * minv;
    minv *= 2U - m0 * minv;
    minv *= 2U - m0 * minv;
    uint64_t neg_minv19 = (uint64_t)(0U - minv) & 0x7FFFFULL;

    uint64_t a = y % m;
    uint64_t b = m;
    uint64_t u = 1ULL;
    uint64_t v = 0ULL;

    for (int outer = 0; outer < PORNIN_U64_OUTER_STEPS; outer++) {
        /* Extract 2k = 40-bit approximation using __builtin_clzll */
        uint64_t c = a | b;
        int m_bits = 64 - __builtin_clzll(c | 1ULL);
        uint64_t use_big = 0ULL - (uint64_t)(m_bits > (2 * PORNIN_U64_K));
        unsigned shift = (unsigned)(m_bits - PORNIN_U64_K) & (unsigned)use_big;

        uint64_t xa_big = ((a >> shift) << PORNIN_U64_K) | (a & 0xFFFFFULL);
        uint64_t xb_big = ((b >> shift) << PORNIN_U64_K) | (b & 0xFFFFFULL);
        uint64_t xa = ct_select_u64(a, xa_big, use_big);
        uint64_t xb = ct_select_u64(b, xb_big, use_big);

        uint64_t fg0, fg1;
        int64_t f0, g0, f1, g1;
        pornin_inner_loop(xa, xb, PORNIN_U64_INNER_STEPS, &fg0, &fg1);
        pornin_unpack_fg(fg0, &f0, &g0);
        pornin_unpack_fg(fg1, &f1, &g1);

        /* Update (a, b) with exact division by 2^19 */
        __int128_t a_signed = ((__int128_t)(__uint128_t)a * f0 +
                               (__int128_t)(__uint128_t)b * g0) >> PORNIN_U64_INNER_STEPS;
        __int128_t b_signed = ((__int128_t)(__uint128_t)a * f1 +
                               (__int128_t)(__uint128_t)b * g1) >> PORNIN_U64_INNER_STEPS;

        uint64_t a_neg = 0ULL - (uint64_t)((unsigned __int128)a_signed >> 127);
        uint64_t b_neg = 0ULL - (uint64_t)((unsigned __int128)b_signed >> 127);

        uint64_t a_next = ((uint64_t)a_signed ^ a_neg) - a_neg;
        uint64_t b_next = ((uint64_t)b_signed ^ b_neg) - b_neg;

        f0 = ct_cond_neg_i64(f0, a_neg);
        g0 = ct_cond_neg_i64(g0, a_neg);
        f1 = ct_cond_neg_i64(f1, b_neg);
        g1 = ct_cond_neg_i64(g1, b_neg);

        uint64_t u_next = pornin_u64_lincomb_div19(u, v, f0, g0, m, neg_minv19);
        uint64_t v_next = pornin_u64_lincomb_div19(u, v, f1, g1, m, neg_minv19);

        a = a_next;
        b = b_next;
        u = u_next;
        v = v_next;
    }

    /* Invertible iff final gcd b == 1; otherwise return 0 */
    uint64_t invertible = ct_eq_mask(b, 1ULL);
    return v & invertible;
}

static inline int u64_bitlen(uint64_t x)
{
    return (x == 0ULL) ? 0 : (64 - __builtin_clzll(x));
}

uint64_t pornin_modinv_u64_trace(uint64_t y, uint64_t m,
                                 pornin_proof_step_t steps_out[PORNIN_U64_OUTER_STEPS])
{
    if (m < 3ULL || (m & 1ULL) == 0ULL) {
        if (steps_out) {
            for (int i = 0; i < PORNIN_U64_OUTER_STEPS; i++) {
                steps_out[i].outer_iter   = i + 1;
                steps_out[i].len_a_before = 0;
                steps_out[i].len_b_before = 0;
                steps_out[i].sum_before   = 0;
                steps_out[i].len_a_after  = 0;
                steps_out[i].len_b_after  = 0;
                steps_out[i].sum_after    = 0;
                steps_out[i].reduction    = 0;
                steps_out[i].active       = 0;
                steps_out[i].bound_ok     = 1;
            }
        }
        return 0ULL;
    }

    uint32_t m0 = (uint32_t)m;
    uint32_t minv = m0;
    minv *= 2U - m0 * minv;
    minv *= 2U - m0 * minv;
    minv *= 2U - m0 * minv;
    minv *= 2U - m0 * minv;
    uint64_t neg_minv19 = (uint64_t)(0U - minv) & 0x7FFFFULL;

    uint64_t a = y % m;
    uint64_t b = m;
    uint64_t u = 1ULL;
    uint64_t v = 0ULL;

    for (int outer = 0; outer < PORNIN_U64_OUTER_STEPS; outer++) {
        int len_a_pre = u64_bitlen(a);
        int len_b_pre = u64_bitlen(b);
        int sum_pre = len_a_pre + len_b_pre;
        int active = (a != 0ULL) ? 1 : 0;

        uint64_t c = a | b;
        int m_bits = 64 - __builtin_clzll(c | 1ULL);
        uint64_t use_big = 0ULL - (uint64_t)(m_bits > (2 * PORNIN_U64_K));
        unsigned shift = (unsigned)(m_bits - PORNIN_U64_K) & (unsigned)use_big;

        uint64_t xa_big = ((a >> shift) << PORNIN_U64_K) | (a & 0xFFFFFULL);
        uint64_t xb_big = ((b >> shift) << PORNIN_U64_K) | (b & 0xFFFFFULL);
        uint64_t xa = ct_select_u64(a, xa_big, use_big);
        uint64_t xb = ct_select_u64(b, xb_big, use_big);

        uint64_t fg0, fg1;
        int64_t f0, g0, f1, g1;
        pornin_inner_loop(xa, xb, PORNIN_U64_INNER_STEPS, &fg0, &fg1);
        pornin_unpack_fg(fg0, &f0, &g0);
        pornin_unpack_fg(fg1, &f1, &g1);

        __int128_t a_signed = ((__int128_t)(__uint128_t)a * f0 +
                               (__int128_t)(__uint128_t)b * g0) >> PORNIN_U64_INNER_STEPS;
        __int128_t b_signed = ((__int128_t)(__uint128_t)a * f1 +
                               (__int128_t)(__uint128_t)b * g1) >> PORNIN_U64_INNER_STEPS;

        uint64_t a_neg = 0ULL - (uint64_t)((unsigned __int128)a_signed >> 127);
        uint64_t b_neg = 0ULL - (uint64_t)((unsigned __int128)b_signed >> 127);

        uint64_t a_next = ((uint64_t)a_signed ^ a_neg) - a_neg;
        uint64_t b_next = ((uint64_t)b_signed ^ b_neg) - b_neg;

        f0 = ct_cond_neg_i64(f0, a_neg);
        g0 = ct_cond_neg_i64(g0, a_neg);
        f1 = ct_cond_neg_i64(f1, b_neg);
        g1 = ct_cond_neg_i64(g1, b_neg);

        uint64_t u_next = pornin_u64_lincomb_div19(u, v, f0, g0, m, neg_minv19);
        uint64_t v_next = pornin_u64_lincomb_div19(u, v, f1, g1, m, neg_minv19);

        a = a_next;
        b = b_next;
        u = u_next;
        v = v_next;

        if (steps_out) {
            int len_a_post = u64_bitlen(a);
            int len_b_post = u64_bitlen(b);
            int sum_post = len_a_post + len_b_post;
            int reduction = sum_pre - sum_post;
            int done_now = (a == 0ULL) ? 1 : 0;

            steps_out[outer].outer_iter   = outer + 1;
            steps_out[outer].len_a_before = len_a_pre;
            steps_out[outer].len_b_before = len_b_pre;
            steps_out[outer].sum_before   = sum_pre;
            steps_out[outer].len_a_after  = len_a_post;
            steps_out[outer].len_b_after  = len_b_post;
            steps_out[outer].sum_after    = sum_post;
            steps_out[outer].reduction    = reduction;
            steps_out[outer].active       = active;
            steps_out[outer].bound_ok     = (done_now || reduction >= PORNIN_U64_INNER_STEPS) ? 1 : 0;
        }
    }

    uint64_t invertible = ct_eq_mask(b, 1ULL);
    return v & invertible;
}
