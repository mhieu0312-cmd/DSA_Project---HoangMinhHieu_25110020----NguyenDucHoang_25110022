#include "gcd.h"

/* Round 1 used signed int for Euclid and unsigned int for Binary GCD.
   Now both use the same unsigned type so the comparison is fair. */

uint32_t euclid32(uint32_t a, uint32_t b)
{
    while (b != 0) {
        uint32_t r = a % b;
        a = b;
        b = r;
    }
    return a;
}

uint64_t euclid64(uint64_t a, uint64_t b)
{
    while (b != 0) {
        uint64_t r = a % b;
        a = b;
        b = r;
    }
    return a;
}

/* Same logic as round 1 (Week1/BenchmarkBinaryGCDAlgorithm.c) */
uint32_t binary32(uint32_t a, uint32_t b)
{
    if (a == 0) return b;
    if (b == 0) return a;

    int k = 0;
    while (((a | b) & 1) == 0) {   /* both even */
        a >>= 1;
        b >>= 1;
        k++;
    }
    while ((a & 1) == 0)
        a >>= 1;

    while (b != 0) {
        while ((b & 1) == 0)
            b >>= 1;
        if (a > b) {
            uint32_t t = a;
            a = b;
            b = t;
        }
        b -= a;
    }
    return a << k;
}

uint64_t binary64(uint64_t a, uint64_t b)
{
    if (a == 0) return b;
    if (b == 0) return a;

    int k = 0;
    while (((a | b) & 1) == 0) {
        a >>= 1;
        b >>= 1;
        k++;
    }
    while ((a & 1) == 0)
        a >>= 1;

    while (b != 0) {
        while ((b & 1) == 0)
            b >>= 1;
        if (a > b) {
            uint64_t t = a;
            a = b;
            b = t;
        }
        b -= a;
    }
    return a << k;
}
