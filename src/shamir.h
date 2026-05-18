#ifndef SHAMIR_H
#define SHAMIR_H

#include <stdint.h>

/* Modular arithmetic helpers mod 257 */
int mod257(int a);
int modInverse(int a);
int modAdd(int a, int b);
int modSub(int a, int b);
int modMul(int a, int b);
int modDiv(int a, int b);

/* Splits blocks of secret pixels of size m into n shadows of size num_blocks bytes each.
   Applies pixel screening to ensure no shadow value equals 256. */
void split_image_to_shadows(const uint8_t *secret_pixels, int m, int k, int n, uint8_t **shadow_buffers, int num_blocks);

/* Recovers original pixels of size m from k shadow buffers.
   Applies Lagrange interpolation mod 257 to reconstruct the coefficients. */
void recover_image_from_shadows(uint8_t *recovered_pixels, int m, int k, const int *x_coords, uint8_t **shadow_buffers, int num_blocks);

#endif /* SHAMIR_H */
