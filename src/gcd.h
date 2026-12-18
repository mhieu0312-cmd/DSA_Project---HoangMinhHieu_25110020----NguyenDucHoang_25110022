#ifndef GCD_H
#define GCD_H

#include <stdint.h>

/* Euclid: gcd(a, b) = gcd(b, a mod b) */
uint32_t euclid32(uint32_t a, uint32_t b);
uint64_t euclid64(uint64_t a, uint64_t b);

/* Binary GCD (Stein): only shift, subtract, compare */
uint32_t binary32(uint32_t a, uint32_t b);
uint64_t binary64(uint64_t a, uint64_t b);

#endif
