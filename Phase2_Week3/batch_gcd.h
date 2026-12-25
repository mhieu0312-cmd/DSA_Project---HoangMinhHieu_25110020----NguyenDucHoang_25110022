/* Phase2_Week3 - Batch GCD (Bernstein 2004 / Heninger et al. 2012)
   Pure C11 implementation built on bigint.h/bigint.c (no GMP).

   Convention for factors_out[i] (100% compatible with pairwise_gcd.h):
     - 0           : safe key (gcd == 1)
     - 1 < f < N_i : leaked prime factor of N_i
     - f == N_i    : zero remainder R_i == 0 (duplicate key N_i == N_j, or both p_i and q_i leaked)
   Returns the total number of weak keys (count of entries with factors_out[i] > 0).
*/

#ifndef BATCH_GCD_H
#define BATCH_GCD_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    size_t tree_levels;       /* number of Product Tree levels (0 if n==0, 1 if n==1) */
    size_t total_nodes;       /* total Product Tree nodes across all levels */
    size_t root_bits;         /* bit length of root product P = prod N_i */
    size_t n_weak_found;      /* total keys with factors_out[i] > 0 */
    size_t n_proper_factors;  /* keys with 1 < factors_out[i] < N_i */
    size_t n_full_zero_rem;   /* keys with factors_out[i] == N_i (R_i == 0) */
    double time_product_ms;   /* wall-clock ms for Product Tree */
    double time_remainder_ms; /* wall-clock ms for Remainder Tree */
    double time_leaf_ms;      /* wall-clock ms for leaf division + Binary GCD */
    double time_total_ms;     /* total wall-clock ms */
} batch_gcd_stats_t;

/* Core Batch GCD scan matching pairwise_gcd.h signature */
size_t batch_gcd_scan(const uint64_t *moduli, size_t n, uint64_t *factors_out);

/* Batch GCD scan with optional tree & phase-timing statistics (stats_out may be NULL) */
size_t batch_gcd_scan_stats(const uint64_t *moduli, size_t n,
                            uint64_t *factors_out, batch_gcd_stats_t *stats_out);

#endif /* BATCH_GCD_H */
