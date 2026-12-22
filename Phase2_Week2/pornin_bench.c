/* Do lai phep do cua Pornin (2020), IACR ePrint 2020/972, muc 3:
   thoi gian nghich dao modulo p = 2^255 - 19.
   Cach do giong bai bao: moi phep do gom 100 lan nghich dao noi tiep (lan sau
   dung ket qua lan truoc), do 2000 lan, bo 1000 lan dau, lay median.

   Khac bai bao: code C thuan (bai bao dung hop ngu), va TurboBoost khong tat.
   rdtsc dem theo tan so co dinh nen "ticks" KHONG phai so chu ky that cua CPU.
   Vi vay chi so sanh ty le FLT / Pornin, khong so sanh so tuyet doi.

   build: make pornin_bench      chay: make bench */

#include "timer_portable.h"
#include <stdio.h>
#include <stdlib.h>
#include "pornin_25519.h"

#define CHAIN    100
#define MEASURES 2000
#define DISCARD  1000
#define KEPT     (MEASURES - DISCARD)
#define NALGO    4

/* so chu ky trong bai bao (Coffee Lake, hop ngu) */
#define PAPER_FLT    9175.0
#define PAPER_PORNIN 6253.0

#ifndef BUILD_FLAGS
#define BUILD_FLAGS "-std=c11 -O3 -Wall -Wextra"
#endif

#define CPU_ENV_NOTE "Portable C11 (no BMI2/ADX asm); TurboBoost/SMT active; RDTSC invariant ticks != true core cycles"

/* ---- FLT ban nhanh: so 255-bit chia thanh 5 manh 51 bit ----
   Cung chuoi mu voi modinv_flt_25519 (254 binh phuong + 11 nhan), chi khac phep nhan:
   moi manh con du 13 bit nen khong phai rut gon het sau moi phep nhan.
   Cach chia 5x51 la cach quen thuoc cho Curve25519 (vd curve25519-donna 64-bit).
   Them vao de xem ty le FLT/Pornin phu thuoc bao nhieu vao phep nhan. */
typedef unsigned __int128 u128;
typedef struct { uint64_t v[5]; } fe51;
#define M51 ((1ULL << 51) - 1)

static inline void fe51_carry(fe51 *r, u128 t[5])
{
    for (int i = 0; i < 4; i++) t[i + 1] += (uint64_t)(t[i] >> 51);
    /* 2^255 = 19 (mod p) nen phan tran cua manh cuoi nhan 19 roi cong ve manh dau */
    uint64_t r0 = ((uint64_t)t[0] & M51) + (uint64_t)(t[4] >> 51) * 19;
    r->v[0] = r0 & M51;
    r->v[1] = ((uint64_t)t[1] & M51) + (r0 >> 51);
    r->v[2] = (uint64_t)t[2] & M51;
    r->v[3] = (uint64_t)t[3] & M51;
    r->v[4] = (uint64_t)t[4] & M51;
}

static inline void fe51_mul(fe51 *r, const fe51 *x, const fe51 *y)
{
    uint64_t a0 = x->v[0], a1 = x->v[1], a2 = x->v[2], a3 = x->v[3], a4 = x->v[4];
    uint64_t b0 = y->v[0], b1 = y->v[1], b2 = y->v[2], b3 = y->v[3], b4 = y->v[4];
    uint64_t c1 = 19 * b1, c2 = 19 * b2, c3 = 19 * b3, c4 = 19 * b4;
    u128 t[5];
    t[0] = (u128)a0 * b0 + (u128)a1 * c4 + (u128)a2 * c3 + (u128)a3 * c2 + (u128)a4 * c1;
    t[1] = (u128)a0 * b1 + (u128)a1 * b0 + (u128)a2 * c4 + (u128)a3 * c3 + (u128)a4 * c2;
    t[2] = (u128)a0 * b2 + (u128)a1 * b1 + (u128)a2 * b0 + (u128)a3 * c4 + (u128)a4 * c3;
    t[3] = (u128)a0 * b3 + (u128)a1 * b2 + (u128)a2 * b1 + (u128)a3 * b0 + (u128)a4 * c4;
    t[4] = (u128)a0 * b4 + (u128)a1 * b3 + (u128)a2 * b2 + (u128)a3 * b1 + (u128)a4 * b0;
    fe51_carry(r, t);
}

/* binh phuong n lan */
static inline void fe51_sqr_n(fe51 *r, const fe51 *x, int n)
{
    fe51 s = *x;
    while (n-- > 0) {
        uint64_t a0 = s.v[0], a1 = s.v[1], a2 = s.v[2], a3 = s.v[3], a4 = s.v[4];
        uint64_t c3 = 19 * a3, c4 = 19 * a4;
        u128 t[5];
        t[0] = (u128)a0 * a0 + (u128)(2 * a1) * c4 + (u128)(2 * a2) * c3;
        t[1] = (u128)(2 * a0) * a1 + (u128)(2 * a2) * c4 + (u128)a3 * c3;
        t[2] = (u128)(2 * a0) * a2 + (u128)a1 * a1 + (u128)(2 * a3) * c4;
        t[3] = (u128)(2 * a0) * a3 + (u128)(2 * a1) * a2 + (u128)a4 * c4;
        t[4] = (u128)(2 * a0) * a4 + (u128)(2 * a1) * a3 + (u128)a2 * a2;
        fe51_carry(&s, t);
    }
    *r = s;
}

static void modinv_flt_5x51(u256_t *out, const u256_t *y)
{
    u256_t y_red;
    fe25519_reduce(&y_red, y);
    const uint64_t *w = y_red.v;
    fe51 z = { { w[0] & M51, ((w[0] >> 51) | (w[1] << 13)) & M51, ((w[1] >> 38) | (w[2] << 26)) & M51,
                 ((w[2] >> 25) | (w[3] << 39)) & M51, w[3] >> 12 } };
    fe51 z2, z9, z11, t0, t1, t2, t3, t4;

    fe51_sqr_n(&z2, &z, 1);
    fe51_sqr_n(&t0, &z2, 2);   fe51_mul(&z9, &t0, &z);
    fe51_mul(&z11, &z9, &z2);
    fe51_sqr_n(&t0, &z11, 1);  fe51_mul(&t0, &t0, &z9);    /* y^(2^5 - 1) */
    fe51_sqr_n(&t1, &t0, 5);   fe51_mul(&t1, &t1, &t0);    /* y^(2^10 - 1) */
    fe51_sqr_n(&t2, &t1, 10);  fe51_mul(&t2, &t2, &t1);    /* y^(2^20 - 1) */
    fe51_sqr_n(&t3, &t2, 20);  fe51_mul(&t3, &t3, &t2);    /* y^(2^40 - 1) */
    fe51_sqr_n(&t2, &t3, 10);  fe51_mul(&t2, &t2, &t1);    /* y^(2^50 - 1) */
    fe51_sqr_n(&t3, &t2, 50);  fe51_mul(&t3, &t3, &t2);    /* y^(2^100 - 1) */
    fe51_sqr_n(&t4, &t3, 100); fe51_mul(&t4, &t4, &t3);    /* y^(2^200 - 1) */
    fe51_sqr_n(&t3, &t4, 50);  fe51_mul(&t3, &t3, &t2);    /* y^(2^250 - 1) */
    fe51_sqr_n(&t3, &t3, 5);   fe51_mul(&t3, &t3, &z11);   /* y^(p - 2) */

    /* ghep 5 manh lai thanh 4 tu 64-bit */
    u256_t r;
    u128 acc = (u128)t3.v[0] + ((u128)t3.v[1] << 51);
    r.v[0] = (uint64_t)acc; acc >>= 64;
    acc += (u128)t3.v[2] << 38;
    r.v[1] = (uint64_t)acc; acc >>= 64;
    acc += (u128)t3.v[3] << 25;
    r.v[2] = (uint64_t)acc; acc >>= 64;
    acc += (u128)t3.v[4] << 12;
    r.v[3] = (uint64_t)acc;
    fe25519_reduce(out, &r);
}

typedef void (*inv_fn)(u256_t *, const u256_t *);

static const char *NAMES[NALGO] = { "flt", "flt_5x51", "classic_ebgcd", "pornin_opt" };
static const inv_fn FUNCS[NALGO] = { modinv_flt_25519, modinv_flt_5x51,
                                     modinv_classic_ebgcd_25519, modinv_pornin_25519 };

typedef struct { double median, min, max; } stat_t;

/* ca 4 cach phai cho cung ket qua (so voi modinv_flt_25519, da test trong pornin_test.c) */
static int check_all(u256_t y)
{
    const u256_t p_minus_1 = { { P25519.v[0] - 1, P25519.v[1], P25519.v[2], P25519.v[3] } };
    const u256_t all_ones = { { UINT64_MAX, UINT64_MAX, UINT64_MAX, UINT64_MAX } };
    const u256_t edge[] = { u256_from_u64(0), u256_from_u64(1), u256_from_u64(2), p_minus_1, P25519, all_ones };
    int n_edge = (int)(sizeof edge / sizeof edge[0]), bad = 0;
    u256_t want, got;

    for (int i = 0; i < 5000; i++) {
        u256_t x = i < n_edge ? edge[i] : y;
        FUNCS[0](&want, &x);
        for (int k = 1; k < NALGO; k++) {
            FUNCS[k](&got, &x);
            bad += !u256_equal(&got, &want);
        }
        fe25519_mul(&y, &y, &y);
        y.v[0] ^= (uint64_t)i;
    }
    printf("kiem tra 5000 so, %d cach: %s (%d sai)\n", NALGO, bad ? "FAIL" : "PASS", bad);
    return bad;
}

static int cmp_double(const void *x, const void *y)
{
    double a = *(const double *)x, b = *(const double *)y;
    return (a > b) - (a < b);
}

static stat_t get_stat(double *t)
{
    qsort(t, KEPT, sizeof(double), cmp_double);
    stat_t s = { (t[KEPT / 2 - 1] + t[KEPT / 2]) / 2, t[0], t[KEPT - 1] };
    return s;
}

/* tra ve 1 neu dung: y * y^-1 = 1, va nghich dao 100 lan (so chan) phai ve lai y */
static int measure(inv_fn f, u256_t y, stat_t *ticks, stat_t *ns)
{
    static double tk[KEPT], tn[KEPT];
    const u256_t start = y, one = u256_from_u64(1);
    u256_t x, prod;

    f(&x, &y);
    fe25519_mul(&prod, &x, &y);
    if (!u256_equal(&prod, &one)) return 0;

    for (int m = 0; m < MEASURES; m++) {
        double n0 = timer_now_ns();
        uint64_t c0 = timer_cycles_start();
        for (int i = 0; i < CHAIN; i++) f(&y, &y);
        uint64_t c1 = timer_cycles_end();
        double n1 = timer_now_ns();
        if (m >= DISCARD) {
            tk[m - DISCARD] = (double)(c1 - c0) / CHAIN;
            tn[m - DISCARD] = (n1 - n0) / CHAIN;
        }
    }
    *ticks = get_stat(tk);
    *ns = get_stat(tn);
    return u256_equal(&y, &start);
}

int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "pornin_bench_summary.csv";
    /* mot so 255-bit bat ky, co dinh de lan nao chay cung giong nhau */
    const u256_t y = { { 0x123456789abcdef1ULL, 0x0fedcba987654321ULL,
                         0x9e3779b97f4a7c15ULL, 0x5a5a5a5a12345678ULL } };
    stat_t ticks[NALGO], ns[NALGO];

    const char *os_name   = timer_os_name();
    const char *arch_name = timer_arch_name();
    const char *timer_src = timer_cycle_source();
#ifdef __VERSION__
    const char *comp_ver  = "gcc " __VERSION__;
#else
    const char *comp_ver  = "unknown";
#endif

    printf("===========================================================================\n");
    printf("PORNIN (2020) MODULAR INVERSION BENCHMARK (p = 2^255 - 19, ePrint 2020/972)\n");
    printf("===========================================================================\n");
    printf("OS / Arch  : %s / %s\n", os_name, arch_name);
    printf("Compiler   : %s\n", comp_ver);
    printf("Flags      : %s\n", BUILD_FLAGS);
    printf("Timer      : %s (wall-clock: ns)\n", timer_src);
    printf("CPU / Note : %s\n", CPU_ENV_NOTE);
    printf("Protocol   : %d chained inversions/measure, %d measures (discard first %d)\n",
           CHAIN, MEASURES, DISCARD);
    printf("===========================================================================\n");
    if (check_all(y) != 0) return 1;
    printf("\n");

    for (int k = 0; k < NALGO; k++) {
        if (!measure(FUNCS[k], y, &ticks[k], &ns[k])) {
            printf("SAI KET QUA: %s\n", NAMES[k]);
            return 1;
        }
    }

    /* Binary mode ("wb") ensures consistent LF ('\n') line endings across Windows & Linux */
    FILE *csv = fopen(path, "wb");
    if (!csv) {
        printf("khong mo duoc file %s\n", path);
        return 1;
    }
    fprintf(csv, "algorithm,median_ticks,min_ticks,max_ticks,median_ns,min_ns,max_ns,"
                 "ratio_vs_pornin,os,arch,compiler,build_flags,timer_source,cpu_note\n");
    printf("%-14s %10s %10s %10s %10s %10s %10s %10s\n",
           "algorithm", "med_ticks", "min_ticks", "max_ticks", "med_ns", "min_ns", "max_ns", "/ pornin");
    for (int k = 0; k < NALGO; k++) {
        double ratio = ticks[k].median / ticks[NALGO - 1].median;
        printf("%-14s %10.1f %10.1f %10.1f %10.1f %10.1f %10.1f %9.3fx\n", NAMES[k],
               ticks[k].median, ticks[k].min, ticks[k].max,
               ns[k].median, ns[k].min, ns[k].max, ratio);
        fprintf(csv, "%s,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.4f,\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\"\n",
                NAMES[k],
                ticks[k].median, ticks[k].min, ticks[k].max,
                ns[k].median, ns[k].min, ns[k].max, ratio,
                os_name, arch_name, comp_ver, BUILD_FLAGS, timer_src, CPU_ENV_NOTE);
    }
    fclose(csv);

    double paper = PAPER_FLT / PAPER_PORNIN;
    double classic_ratio = ticks[2].median / ticks[NALGO - 1].median;
    printf("\nSpeedup summary vs Pornin (2020) Algorithm 2:\n");
    printf("  Classic-509 / Pornin : %.3fx\n", classic_ratio);
    printf("  Paper FLT / Pornin   : %.3fx (Coffee Lake asm: %.0f / %.0f cycles)\n",
           paper, PAPER_FLT, PAPER_PORNIN);
    for (int k = 0; k < 2; k++) {
        double ours = ticks[k].median / ticks[NALGO - 1].median;
        printf("  %-11s / Pornin : %.3fx (diff vs paper: %+.1f%%)\n",
               NAMES[k], ours, (ours / paper - 1) * 100);
    }
    printf("CSV written (LF): %s\n", path);
    return 0;
}
