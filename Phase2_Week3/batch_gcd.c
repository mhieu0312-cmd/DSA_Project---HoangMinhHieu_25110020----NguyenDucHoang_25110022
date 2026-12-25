/* Phase2_Week3 - Batch GCD (Bernstein 2004 / Heninger et al. 2012)
   Product Tree (bottom-up) -> Remainder Tree (top-down with eager free) -> Leaf Binary GCD
*/

#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "batch_gcd.h"
#include "bigint.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
static double bg_now_ms(void)
{
    static LARGE_INTEGER freq = { { 0, 0 } };
    LARGE_INTEGER cnt;
    if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&cnt);
    return (double)cnt.QuadPart * 1e3 / (double)freq.QuadPart;
}
#else
#include <time.h>
static double bg_now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e3 + (double)ts.tv_nsec * 1e-6;
}
#endif

/* Branchless Binary GCD using __builtin_ctzll.
   Convention: gcd(N_i, 0) == N_i (handles R_i == 0 at leaf). */
static inline uint64_t gcd_u64_ctz(uint64_t a, uint64_t b)
{
    if (a == 0ULL) return b;
    if (b == 0ULL) return a;
    int k = __builtin_ctzll(a | b);
    a >>= __builtin_ctzll(a);
    b >>= __builtin_ctzll(b);
    while (a != b) {
        uint64_t d = b - a;
        uint64_t mask = 0ULL - (uint64_t)(b < a);
        a += d & mask;
        b = ((d ^ mask) - mask) >> __builtin_ctzll(d);
    }
    return a << k;
}

static void free_bi_array(bigint_t *arr, size_t count)
{
    if (!arr) return;
    for (size_t i = 0U; i < count; i++) {
        bi_free(&arr[i]);
    }
    free(arr);
}

static bigint_t *alloc_bi_array(size_t count)
{
    bigint_t *arr = (bigint_t *)malloc(count * sizeof(bigint_t));
    if (!arr) return NULL;
    for (size_t i = 0U; i < count; i++) {
        bi_init(&arr[i]);
    }
    return arr;
}

size_t batch_gcd_scan_stats(const uint64_t *moduli, size_t n,
                            uint64_t *factors_out, batch_gcd_stats_t *stats_out)
{
    batch_gcd_stats_t st;
    memset(&st, 0, sizeof(st));

    if (n == 0U || moduli == NULL || factors_out == NULL) {
        if (stats_out) *stats_out = st;
        return 0U;
    }

    if (n == 1U) {
        factors_out[0] = 0ULL;
        st.tree_levels = 1U;
        st.total_nodes = 1U;
        st.root_bits = (moduli[0] == 0ULL) ? 0U : (size_t)(64 - __builtin_clzll(moduli[0]));
        if (stats_out) *stats_out = st;
        return 0U;
    }

    double t_all0 = bg_now_ms();

    /* Compute Product Tree level widths (L <= 65 for any 64-bit size_t) */
    size_t level_len[66];
    bigint_t *prod[66];
    memset(prod, 0, sizeof(prod));

    size_t L = 0U;
    level_len[L++] = n;
    while (level_len[L - 1U] > 1U) {
        level_len[L] = (level_len[L - 1U] + 1U) / 2U;
        L++;
    }

    bigint_t *cur_rem = NULL;
    size_t    cur_rem_len = 0U;
    bigint_t *next_rem = NULL;
    size_t    next_rem_len = 0U;
    bigint_t  sq;
    bi_init(&sq);

    size_t weak_found = 0U;

    /* -----------------------------------------------------------------------
       Phase 1: Product Tree (bottom-up)
       ----------------------------------------------------------------------- */
    double t_prod0 = bg_now_ms();

    prod[0] = alloc_bi_array(n);
    if (!prod[0]) goto oom;
    for (size_t i = 0U; i < n; i++) {
        bi_from_u64(&prod[0][i], moduli[i]);
    }
    st.total_nodes += n;

    for (size_t lv = 1U; lv < L; lv++) {
        size_t cnt = level_len[lv];
        size_t prev_cnt = level_len[lv - 1U];
        prod[lv] = alloc_bi_array(cnt);
        if (!prod[lv]) goto oom;
        st.total_nodes += cnt;

        for (size_t j = 0U; j < cnt; j++) {
            size_t left = 2U * j;
            size_t right = left + 1U;
            if (right < prev_cnt) {
                bi_mul(&prod[lv][j], &prod[lv - 1U][left], &prod[lv - 1U][right]);
            } else {
                /* Odd node at end of level: promote directly */
                bi_copy(&prod[lv][j], &prod[lv - 1U][left]);
            }
        }
    }

    st.tree_levels = L;
    st.root_bits = bi_bitlen(&prod[L - 1U][0]);
    st.time_product_ms = bg_now_ms() - t_prod0;

    /* -----------------------------------------------------------------------
       Phase 2: Remainder Tree (top-down, freeing consumed levels immediately)
       ----------------------------------------------------------------------- */
    double t_rem0 = bg_now_ms();

    cur_rem = alloc_bi_array(1U);
    if (!cur_rem) goto oom;
    cur_rem_len = 1U;
    bi_swap(&cur_rem[0], &prod[L - 1U][0]);
    free_bi_array(prod[L - 1U], level_len[L - 1U]);
    prod[L - 1U] = NULL;

    for (size_t lv = L - 1U; lv > 0U; lv--) {
        size_t child_lv = lv - 1U;
        size_t cnt = level_len[child_lv];

        next_rem = alloc_bi_array(cnt);
        if (!next_rem) goto oom;
        next_rem_len = cnt;

        for (size_t i = 0U; i < cnt; i++) {
            size_t parent = i / 2U;
            if (i == cnt - 1U && (cnt & 1U) == 1U) {
                /* Sole child of parent: P[child_lv][i] == P[lv][parent], so
                   cur_rem[parent] is already reduced modulo P[child_lv][i]^2. */
                bi_swap(&next_rem[i], &cur_rem[parent]);
            } else {
                bi_sqr(&sq, &prod[child_lv][i]);
                bi_mod(&next_rem[i], &cur_rem[parent], &sq);
            }
        }

        /* Release parent remainder layer and consumed product layer immediately */
        free_bi_array(cur_rem, cur_rem_len);
        cur_rem = next_rem;
        cur_rem_len = next_rem_len;
        next_rem = NULL;
        next_rem_len = 0U;

        free_bi_array(prod[child_lv], level_len[child_lv]);
        prod[child_lv] = NULL;
    }

    st.time_remainder_ms = bg_now_ms() - t_rem0;

    /* -----------------------------------------------------------------------
       Phase 3: Leaf Extraction (r = R_i, q = r / N_i, g = gcd(N_i, q))
       ----------------------------------------------------------------------- */
    double t_leaf0 = bg_now_ms();

    for (size_t i = 0U; i < n; i++) {
        uint64_t ni = moduli[i];
        if (ni <= 1ULL) {
            factors_out[i] = 0ULL;
            continue;
        }
        unsigned __int128 r = bi_to_u128(&cur_rem[i]);
        uint64_t q = (uint64_t)(r / (unsigned __int128)ni);
        uint64_t g = gcd_u64_ctz(ni, q);
        if (g <= 1ULL) {
            factors_out[i] = 0ULL;
        } else {
            factors_out[i] = g;
            weak_found++;
            if (g < ni) {
                st.n_proper_factors++;
            } else {
                st.n_full_zero_rem++;
            }
        }
    }

    st.time_leaf_ms = bg_now_ms() - t_leaf0;
    st.n_weak_found = weak_found;
    st.time_total_ms = bg_now_ms() - t_all0;

    bi_free(&sq);
    free_bi_array(cur_rem, cur_rem_len);
    if (stats_out) *stats_out = st;
    return weak_found;

oom:
    fprintf(stderr, "batch_gcd: out of memory\n");
    bi_free(&sq);
    free_bi_array(cur_rem, cur_rem_len);
    free_bi_array(next_rem, next_rem_len);
    for (size_t lv = 0U; lv < L; lv++) {
        free_bi_array(prod[lv], level_len[lv]);
    }
    memset(factors_out, 0, n * sizeof(uint64_t));
    if (stats_out) *stats_out = st;
    return 0U;
}

size_t batch_gcd_scan(const uint64_t *moduli, size_t n, uint64_t *factors_out)
{
    return batch_gcd_scan_stats(moduli, n, factors_out, NULL);
}
