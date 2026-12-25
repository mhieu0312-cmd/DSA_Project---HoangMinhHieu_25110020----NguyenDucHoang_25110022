#ifndef RSA_DATASET_H
#define RSA_DATASET_H

#include <stddef.h>
#include <stdint.h>

#define RSA_PUBLIC_E 65537ULL

typedef struct {
    size_t    n_keys;
    uint64_t  seed;
    uint64_t *moduli;      /* N_i = p_i * q_i (64-bit) */
    uint32_t *true_p;      /* thua so bi mat p_i, chi dung de kiem chung */
    uint32_t *true_q;      /* thua so bi mat q_i */
    uint8_t  *is_weak;     /* 1 neu khoa dung chung thua so hoac bi trung, 0 neu an toan */
    size_t    n_weak_true; /* tong so khoa yeu da cai vao */
} rsa_dataset_t;

/* 1 neu n la so nguyen to, 0 neu khong */
int  rsa_is_prime_u32(uint32_t n);

/* Tra ve 0 neu thanh cong, -1 neu tham so sai hoac het bo nho.
   weak_ratio trong [0, 1]. Cung n_keys, seed, weak_ratio thi ra cung bo khoa. */
int  rsa_dataset_generate(rsa_dataset_t *ds, size_t n_keys, uint64_t seed, double weak_ratio);
void rsa_dataset_free(rsa_dataset_t *ds);

#endif
