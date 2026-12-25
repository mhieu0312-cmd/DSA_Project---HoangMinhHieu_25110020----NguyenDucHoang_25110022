#ifndef PAIRWISE_GCD_H
#define PAIRWISE_GCD_H

#include <stddef.h>
#include <stdint.h>

/* Quy uoc cho factors_out[i] (giong batch_gcd.h):
 *   - 0          : khoa an toan
 *   - 1 < f < N_i: thua so nguyen to bi lo
 *   - f == N_i   : khoa bi trung hoan toan voi khoa khac
 * Tra ve tong so khoa co factors_out[i] > 0. Cac moduli phai lon hon 1. */
size_t pairwise_gcd_euclid(const uint64_t *moduli, size_t n, uint64_t *factors_out);
size_t pairwise_gcd_branchless(const uint64_t *moduli, size_t n, uint64_t *factors_out);

/* Tu thua so factor_p tinh lai khoa bi mat d roi thu (m^e)^d = m (mod N).
 * Tra ve 1 neu dung (ghi d vao d_out, d_out co the NULL), 0 neu khong khoi phuc duoc.
 * Khoa trung (factor_p == N) tra ve 0 vi khong tach duoc p, q. */
int rsa_recover_and_verify(uint64_t N, uint64_t e, uint64_t factor_p,
                           uint64_t *d_out, uint64_t test_msg);

#endif
