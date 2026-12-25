/* Sinh bo khoa RSA 64-bit (tu tao, khong phai khoa that) co cai san khoa yeu:
   - cum yeu : 2-5 khoa dung chung dung 1 thua so
   - 2 khoa trung hoan toan (N_i = N_j), chi co khi can tu 4 khoa yeu tro len
   Ngoai nhung cho co tinh cai, khong so nguyen to nao duoc dung 2 lan. */

#include "rsa_dataset.h"
#include <stdlib.h>
#include <string.h>

/* Chi co khoang 48 trieu so nguyen to trong khoang dang dung, nen gioi han so khoa */
#define MAX_KEYS ((size_t)1 << 22)

/* xorshift64*, giong bo random tuan 1 */
static uint64_t next_rand(uint64_t *state)
{
    uint64_t x = *state;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    *state = x;
    return x * 0x2545F4914F6CDD1DULL;
}

static uint32_t pow_mod(uint32_t base, uint32_t exp, uint32_t n)
{
    uint64_t r = 1, b = base % n;
    for (; exp > 0; exp >>= 1) {
        if (exp & 1) r = r * b % n;
        b = b * b % n;
    }
    return (uint32_t)r;
}

/* Miller-Rabin voi co so 2, 7, 61: dung chac chan voi moi so 32-bit */
int rsa_is_prime_u32(uint32_t n)
{
    static const uint32_t bases[] = { 2, 7, 61 };

    if (n < 2) return 0;
    for (int i = 0; i < 3; i++)
        if (n % bases[i] == 0) return n == bases[i];

    uint32_t d = n - 1;
    int s = 0;
    while ((d & 1) == 0) { d >>= 1; s++; }

    for (int i = 0; i < 3; i++) {
        uint64_t x = pow_mod(bases[i], d, n);
        if (x == 1 || x == n - 1) continue;
        int r = 1;
        for (; r < s; r++) {
            x = x * x % n;
            if (x == n - 1) break;
        }
        if (r == s) return 0;
    }
    return 1;
}

/* Bang bam ghi cac so nguyen to da dung (0 = o trong) */
typedef struct {
    uint32_t *slot;
    size_t    mask;
} used_set_t;

/* 1 neu p chua co va vua duoc them vao, 0 neu da co */
static int used_add(used_set_t *u, uint32_t p)
{
    size_t i = (p * 2654435761u) & u->mask;
    while (u->slot[i] != 0) {
        if (u->slot[i] == p) return 0;
        i = (i + 1) & u->mask;
    }
    u->slot[i] = p;
    return 1;
}

/* So nguyen to moi trong [0xC0000000, 2^32): tich 2 so luon du 64 bit.
   Bo p co p - 1 chia het cho e, vi khi do khong tinh duoc d. */
static uint32_t new_prime(uint64_t *state, used_set_t *used)
{
    for (;;) {
        uint32_t p = (uint32_t)(next_rand(state) >> 32) | 0xC0000001u;
        if ((p - 1) % RSA_PUBLIC_E != 0 && rsa_is_prime_u32(p) && used_add(used, p))
            return p;
    }
}

static void set_key(rsa_dataset_t *ds, size_t i, uint32_t p, uint32_t q, int weak)
{
    ds->true_p[i] = p;
    ds->true_q[i] = q;
    ds->moduli[i] = (uint64_t)p * q;
    ds->is_weak[i] = (uint8_t)weak;
}

static void swap_keys(rsa_dataset_t *ds, size_t i, size_t j)
{
    uint32_t p = ds->true_p[i], q = ds->true_q[i];
    int weak = ds->is_weak[i];
    set_key(ds, i, ds->true_p[j], ds->true_q[j], ds->is_weak[j]);
    set_key(ds, j, p, q, weak);
}

int rsa_dataset_generate(rsa_dataset_t *ds, size_t n_keys, uint64_t seed, double weak_ratio)
{
    if (ds == NULL) return -1;
    memset(ds, 0, sizeof *ds);
    if (n_keys == 0 || n_keys > MAX_KEYS || !(weak_ratio >= 0.0 && weak_ratio <= 1.0)) return -1;

    size_t cap = 16;
    while (cap < 4 * n_keys) cap *= 2;   /* toi da 2 * n_keys so, bang day khong qua nua */
    used_set_t used = { calloc(cap, sizeof(uint32_t)), cap - 1 };

    ds->moduli  = malloc(n_keys * sizeof *ds->moduli);
    ds->true_p  = malloc(n_keys * sizeof *ds->true_p);
    ds->true_q  = malloc(n_keys * sizeof *ds->true_q);
    ds->is_weak = malloc(n_keys * sizeof *ds->is_weak);
    if (!used.slot || !ds->moduli || !ds->true_p || !ds->true_q || !ds->is_weak) {
        free(used.slot);
        rsa_dataset_free(ds);
        return -1;
    }
    ds->n_keys = n_keys;
    ds->seed = seed;

    uint64_t state = seed ? seed : 1;    /* xorshift khong chay duoc voi trang thai 0 */

    /* 1 khoa yeu thi khong co khoa nao de dung chung, nen lam tron len 2 */
    size_t weak = (size_t)((double)n_keys * weak_ratio + 0.5);
    if (weak == 1) weak = n_keys >= 2 ? 2 : 0;
    ds->n_weak_true = weak;

    size_t i = 0;
    if (weak >= 4) {
        uint32_t p = new_prime(&state, &used), q = new_prime(&state, &used);
        set_key(ds, i++, p, q, 1);
        set_key(ds, i++, p, q, 1);
    }
    while (i < weak) {
        size_t left = weak - i, size = 2 + next_rand(&state) % 3;
        if (size > left) size = left;
        if (left - size == 1) size++;    /* khong de sot lai 1 khoa le */
        uint32_t shared = new_prime(&state, &used);
        for (; size > 0; size--) {
            uint32_t other = new_prime(&state, &used);
            if (next_rand(&state) >> 63) set_key(ds, i++, shared, other, 1);
            else                         set_key(ds, i++, other, shared, 1);
        }
    }
    while (i < n_keys) {
        uint32_t p = new_prime(&state, &used), q = new_prime(&state, &used);
        set_key(ds, i++, p, q, 0);
    }

    /* xao tron de khoa yeu nam rai rac */
    for (i = n_keys - 1; i > 0; i--)
        swap_keys(ds, i, next_rand(&state) % (i + 1));

    free(used.slot);
    return 0;
}

void rsa_dataset_free(rsa_dataset_t *ds)
{
    if (ds == NULL) return;
    free(ds->moduli);
    free(ds->true_p);
    free(ds->true_q);
    free(ds->is_weak);
    memset(ds, 0, sizeof *ds);
}
