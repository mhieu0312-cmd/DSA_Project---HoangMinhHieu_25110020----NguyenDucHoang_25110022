#ifndef INPUTS_H
#define INPUTS_H

#include <stdint.h>

enum { CAT_RANDOM, CAT_COPRIME, CAT_STRUCTURED, CAT_FIBONACCI, NUM_CATS };

extern const char *CAT_NAMES[NUM_CATS];

void rng_seed(uint64_t seed);
uint64_t rng_next(void);

uint64_t fib(int k);

/* fill a[], b[] with n pairs of category cat, every value fits in `bits` bits (32 or 64) */
void make_pairs(int cat, int bits, int n, uint64_t *a, uint64_t *b);

#endif
