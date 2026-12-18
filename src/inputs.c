#include "inputs.h"
#include "gcd.h"

const char *CAT_NAMES[NUM_CATS] = { "random", "coprime", "structured", "fibonacci" };

/* xorshift64* - replaces rand(), because rand() on Windows only goes up to 32767 */
static uint64_t state = 88172645463325252ULL;

void rng_seed(uint64_t seed)
{
    state = seed ? seed : 88172645463325252ULL;
}

uint64_t rng_next(void)
{
    state ^= state >> 12;
    state ^= state << 25;
    state ^= state >> 27;
    return state * 2685821657736338717ULL;
}

/* random number with at most `bits` bits, never 0 */
static uint64_t rand_bits(int bits)
{
    uint64_t x = rng_next() >> (64 - bits);
    return x ? x : 1;
}

/* F(0)=0, F(1)=1. F(93) is the largest that fits in uint64 */
uint64_t fib(int k)
{
    uint64_t x = 0, y = 1;
    for (int i = 0; i < k; i++) {
        uint64_t t = x + y;
        x = y;
        y = t;
    }
    return x;
}

void make_pairs(int cat, int bits, int n, uint64_t *a, uint64_t *b)
{
    /* largest k with F(k) < 2^bits: F(47) for 32-bit, F(93) for 64-bit */
    int kmax = (bits == 32) ? 47 : 93;

    for (int i = 0; i < n; i++) {
        if (cat == CAT_RANDOM) {
            a[i] = rand_bits(bits);
            b[i] = rand_bits(bits);
        } else if (cat == CAT_COPRIME) {
            do {
                a[i] = rand_bits(bits);
                b[i] = rand_bits(bits);
            } while (euclid64(a[i], b[i]) != 1);
        } else if (cat == CAT_STRUCTURED) {
            /* same idea as round 1: common * 2^x, common * 2^y, x,y in 0..2 */
            uint64_t common = rand_bits(bits - 2);
            a[i] = common << (rng_next() % 3);
            b[i] = common << (rng_next() % 3);
        } else {
            /* worst case for Euclid: two consecutive Fibonacci numbers */
            int k = kmax - (int)(rng_next() % 10);
            a[i] = fib(k);
            b[i] = fib(k - 1);
        }
    }
}
