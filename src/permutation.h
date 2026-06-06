#ifndef PERMUTATION_H
#define PERMUTATION_H

#include <stdint.h>

void setSeed(int64_t s);
uint8_t nextChar(void);

/* Applies the byte-wise XOR permutation to the pixel sequence of size m using the 2-byte seed. */
void permute_pixels(uint8_t *pixels, int m, uint16_t seed_val);

/* Reverses the byte-wise XOR permutation of size m using the 2-byte seed. */
void unpermute_pixels(uint8_t *pixels, int m, uint16_t seed_val);

#endif /* PERMUTATION_H */
