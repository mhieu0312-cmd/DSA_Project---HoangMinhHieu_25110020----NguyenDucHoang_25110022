/* Phase2_Week2 - Thomas Pornin (2020), "Optimized Binary GCD for Modular Inversion"
   IACR ePrint 2020/972 (revised with Tim Taubert's k - 1 inner-step fix)
   - Portable C11 (4-limb uint64_t arithmetic, __uint128_t / __int128_t, __builtin_clzll)
   - Prime field modulus p = 2^255 - 19 (Curve25519)
   - Three modular inversion implementations over GF(2^255 - 19):
       1) modinv_flt_25519           : Fermat's Little Theorem y^(p-2) mod p (addition chain)
       2) modinv_classic_ebgcd_25519 : Algorithm 1 constant-time (fixed 509 steps)
       3) modinv_pornin_25519        : Algorithm 2 constant-time (k = 31, 30 inner steps x 17 outer)
   - General odd 64-bit modular inversion:
       4) pornin_modinv_u64          : Algorithm 2 constant-time (k = 20, 19 inner steps x 7 outer)
*/

#ifndef PORNIN_25519_H
#define PORNIN_25519_H

#include <stdint.h>

#define PORNIN_25519_K           31
#define PORNIN_25519_INNER_STEPS (PORNIN_25519_K - 1) /* 30 (Tim Taubert fix) */
#define PORNIN_25519_OUTER_STEPS 17                   /* 17 * 30 = 510 >= 509 */

#define PORNIN_U64_K             20                   /* 2k = 40 < 64 triggers approx */
#define PORNIN_U64_INNER_STEPS   (PORNIN_U64_K - 1)   /* 19 */
#define PORNIN_U64_OUTER_STEPS   7                    /* 7 * 19 = 133 >= 127 */

typedef struct {
    uint64_t v[4]; /* little-endian 64-bit limbs: v[0] + v[1]*2^64 + v[2]*2^128 + v[3]*2^192 */
} u256_t;

typedef struct {
    int outer_iter;   /* 1..PORNIN_25519_OUTER_STEPS */
    int len_a_before;
    int len_b_before;
    int sum_before;   /* len(a) + len(b) before outer step */
    int len_a_after;
    int len_b_after;
    int sum_after;    /* len(a) + len(b) after outer step */
    int reduction;    /* sum_before - sum_after */
    int active;       /* 1 if a != 0 before step */
    int bound_ok;     /* 1 if a_after == 0 or reduction >= k - 1 */
} pornin_proof_step_t;

/* Prime modulus p = 2^255 - 19 */
extern const u256_t P25519;

/* Basic 256-bit & GF(2^255 - 19) helpers */
u256_t u256_from_u64(uint64_t x);
int    u256_is_zero(const u256_t *a);
int    u256_equal(const u256_t *a, const u256_t *b);
int    u256_bitlen(const u256_t *a);

void fe25519_reduce(u256_t *r, const u256_t *a);
void fe25519_add(u256_t *r, const u256_t *a, const u256_t *b);
void fe25519_sub(u256_t *r, const u256_t *a, const u256_t *b);
void fe25519_mul(u256_t *r, const u256_t *a, const u256_t *b);
void fe25519_sqr(u256_t *r, const u256_t *a);

/* Modular inversion modulo p = 2^255 - 19 (returns 0 if y == 0 mod p) */
void modinv_flt_25519(u256_t *out, const u256_t *y);
void modinv_classic_ebgcd_25519(u256_t *out, const u256_t *y);
void modinv_pornin_25519(u256_t *out, const u256_t *y);

/* Instrumented Pornin Algorithm 2 for Appendix A bit-length reduction verification */
void modinv_pornin_25519_trace(u256_t *out, const u256_t *y,
                               pornin_proof_step_t steps_out[PORNIN_25519_OUTER_STEPS]);

/* General odd 64-bit modular inversion using Pornin Algorithm 2 (k = 20, 2k = 40 < 64).
   Returns y^-1 mod m in [1, m-1] if gcd(y, m) == 1 and m >= 3 is odd; returns 0 otherwise. */
uint64_t pornin_modinv_u64(uint64_t y, uint64_t m);

/* Instrumented 64-bit Pornin Algorithm 2 for Appendix A bit-length reduction verification */
uint64_t pornin_modinv_u64_trace(uint64_t y, uint64_t m,
                                 pornin_proof_step_t steps_out[PORNIN_U64_OUTER_STEPS]);

#endif /* PORNIN_25519_H */
