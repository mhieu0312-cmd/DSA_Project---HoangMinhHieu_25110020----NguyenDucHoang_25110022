/* Phase2_Week3 - Pure C11 Arbitrary-Precision Unsigned Integer Library (base 2^64)
   Designed for Heninger et al. (2012) Batch GCD (Product Tree & Remainder Tree)
   - Zero external dependencies (no GMP); portable across Windows MinGW GCC & Ubuntu GCC
   - Little-endian uint64_t limbs, invariant: len == 0 for zero, d[len - 1] != 0 otherwise
   - Schoolbook + Karatsuba multiplication & squaring (O(n^1.585))
   - 1-limb fast path + Knuth Algorithm D + Newton-Raphson/Barrett fast division (O(M(n)))
*/

#ifndef BIGINT_H
#define BIGINT_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint64_t *d;   /* little-endian limbs: sum_{i=0}^{len-1} d[i] * 2^(64*i) */
    size_t    len; /* number of significant limbs (0 iff value == 0) */
    size_t    cap; /* allocated capacity in limbs */
} bigint_t;

/* Lifecycle & conversion */
void        bi_init(bigint_t *a);
void        bi_free(bigint_t *a);
void        bi_zero(bigint_t *a);
void        bi_from_u64(bigint_t *a, uint64_t val);
void        bi_from_u128(bigint_t *a, __uint128_t val);
void        bi_copy(bigint_t *dst, const bigint_t *src);
void        bi_swap(bigint_t *a, bigint_t *b);
int         bi_is_zero(const bigint_t *a);
int         bi_cmp(const bigint_t *a, const bigint_t *b);
size_t      bi_bitlen(const bigint_t *a);
__uint128_t bi_to_u128(const bigint_t *a);

/* Basic arithmetic & shifts (aliasing-safe) */
void bi_add(bigint_t *r, const bigint_t *a, const bigint_t *b);
void bi_sub(bigint_t *r, const bigint_t *a, const bigint_t *b); /* assumes a >= b */
void bi_shl_limbs(bigint_t *r, const bigint_t *a, size_t k);
void bi_shr_limbs(bigint_t *r, const bigint_t *a, size_t k);
void bi_shl_bits(bigint_t *r, const bigint_t *a, size_t bits);
void bi_shr_bits(bigint_t *r, const bigint_t *a, size_t bits);

/* Multiplication & squaring (schoolbook < 32 limbs, Karatsuba >= 32 limbs) */
void bi_mul(bigint_t *r, const bigint_t *a, const bigint_t *b);
void bi_sqr(bigint_t *r, const bigint_t *a);

/* Division & remainder (1-limb fast path, Knuth D < 64 limbs, Newton-Barrett >= 64 limbs)
   Either q or r may be NULL if not needed. Aborts on division by zero. */
void bi_divmod(bigint_t *q, bigint_t *r, const bigint_t *a, const bigint_t *b);
void bi_mod(bigint_t *r, const bigint_t *a, const bigint_t *b);

/* Built-in self-test suite (returns 0 on 100% PASS, non-zero on failure) */
int  bi_run_selftest(void);

#endif /* BIGINT_H */
