/* Checks the input range of round 1: rand() % 90000 + 10001
   On Windows RAND_MAX is 32767, so the range is not 10001..100000 as we thought. */
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int lo = 1 << 30, hi = 0;
    srand(12345);
    for (int i = 0; i < 1000000; i++) {
        int a = rand() % 90000 + 10001;
        if (a < lo) lo = a;
        if (a > hi) hi = a;
    }
    printf("RAND_MAX = %d\n", RAND_MAX);
    printf("rand() %% 90000 + 10001 over 1,000,000 calls: min = %d, max = %d\n", lo, hi);
    printf("expected range 10001..100000\n");
    return 0;
}
