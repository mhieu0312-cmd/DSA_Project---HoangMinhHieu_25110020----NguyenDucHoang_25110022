/* Correctness tests for week 1. Prints PASS/FAIL for every case. */
#include <stdio.h>
#include <stdint.h>
#include "../src/gcd.h"
#include "../src/inputs.h"

static int fails = 0;

static void check(const char *name, uint64_t got, uint64_t want)
{
    if (got == want) {
        printf("PASS  %-40s = %llu\n", name, (unsigned long long)got);
    } else {
        printf("FAIL  %-40s = %llu (expected %llu)\n", name,
               (unsigned long long)got, (unsigned long long)want);
        fails++;
    }
}

static void check_both(const char *name, uint64_t a, uint64_t b, uint64_t want)
{
    char buf[80];
    sprintf(buf, "euclid64 %s", name);
    check(buf, euclid64(a, b), want);
    sprintf(buf, "binary64 %s", name);
    check(buf, binary64(a, b), want);
    if (a <= 0xFFFFFFFFu && b <= 0xFFFFFFFFu) {
        sprintf(buf, "euclid32 %s", name);
        check(buf, euclid32((uint32_t)a, (uint32_t)b), want);
        sprintf(buf, "binary32 %s", name);
        check(buf, binary32((uint32_t)a, (uint32_t)b), want);
    }
}

int main(void)
{
    /* hand-checked examples (same ones as the round 1 report) */
    check_both("(48, 18)", 48, 18, 6);
    check_both("(99, 78)", 99, 78, 3);

    /* edge cases */
    check_both("(0, 0)", 0, 0, 0);
    check_both("(0, 7)", 0, 7, 7);
    check_both("(7, 0)", 7, 0, 7);
    check_both("(12345, 12345)", 12345, 12345, 12345);
    check_both("(1, 4294967295)", 1, 4294967295u, 1);
    check_both("(2^31, 2^20)", 1u << 31, 1u << 20, 1u << 20);
    check_both("(2^63, 2^40)", 1ULL << 63, 1ULL << 40, 1ULL << 40);
    check_both("(F47, F46) 32-bit worst case", fib(47), fib(46), 1);
    check_both("(F93, F92) 64-bit worst case", fib(93), fib(92), 1);
    check_both("(UINT64_MAX, UINT64_MAX-1)", UINT64_MAX, UINT64_MAX - 1, 1);

    /* F(93) must be the last Fibonacci number that fits in 64 bits */
    check("F(93) value", fib(93), 12200160415121876738ULL);

    /* random cross check: g must divide a and b, and gcd(a/g, b/g) must be 1 */
    rng_seed(1);
    int bad = 0;
    for (int i = 0; i < 200000; i++) {
        uint64_t a = rng_next() >> (rng_next() % 64);
        uint64_t b = rng_next() >> (rng_next() % 64);
        uint64_t g = euclid64(a, b);
        if (g != binary64(a, b)) bad++;
        else if (g != 0 && (a % g != 0 || b % g != 0 || euclid64(a / g, b / g) != 1)) bad++;
    }
    check("random cross check, bad pairs (200000)", bad, 0);

    printf("\n%s (%d failed)\n", fails ? "SOME TESTS FAILED" : "ALL TESTS PASSED", fails);
    return fails != 0;
}
