#include "shamir.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int mod257(int a) {
    int val = a % 257;
    if (val < 0) val += 257;
    return val;
}

int modInverse(int a) {
    a = mod257(a);
    if (a == 0) return 0;
    int res = 1;
    int base = a;
    int exp = 255;
    while (exp > 0) {
        if (exp & 1) res = (res * base) % 257;
        base = (base * base) % 257;
        exp >>= 1;
    }
    return res;
}

int modAdd(int a, int b) {
    return mod257(a + b);
}

int modSub(int a, int b) {
    return mod257(a - b);
}

int modMul(int a, int b) {
    return mod257(a * b);
}

int modDiv(int a, int b) {
    return modMul(a, modInverse(b));
}

void poly_mult_x_minus_c(int *coeff, int degree, int c) {
    int new_coeff[12] = {0};
    new_coeff[0] = modMul(mod257(-c), coeff[0]);
    for (int p = 1; p <= degree; p++) {
        new_coeff[p] = modAdd(coeff[p - 1], modMul(mod257(-c), coeff[p]));
    }
    new_coeff[degree + 1] = coeff[degree];
    for (int p = 0; p <= degree + 1; p++) {
        coeff[p] = new_coeff[p];
    }
}

int split_image_to_shadows(uint8_t *secret_pixels, int m, int k, int n, uint8_t **shadow_buffers, int num_blocks) {
    uint8_t *block = (uint8_t *)malloc(k);
    if (!block) {
        fprintf(stderr, "Error: Falla en la asignacion de memoria.\n");
        return -1;
    }

    for (int block_idx = 0; block_idx < num_blocks; block_idx++) {
        int start = block_idx * k;
        for (int p = 0; p < k; p++) {
            if (start + p < m) {
                block[p] = secret_pixels[start + p];
            } else {
                block[p] = 0;
            }
        }

        int original_val = block[k - 1];

        for (int attempt = 0; attempt < 50; attempt++) {
            int candidate;
            if (attempt == 0) {
                candidate = original_val;
            } else {
                int offset = (attempt + 1) / 2;
                if (attempt % 2 == 1) {
                    candidate = original_val + offset;
                } else {
                    candidate = original_val - offset;
                }
            }

            if (candidate < 0 || candidate > 255) {
                continue;
            }

            /* Test candidate for 256 values */
            int has_256 = 0;
            for (int x = 1; x <= n; x++) {
                int sum = 0;
                int x_pow = 1;
                for (int p = 0; p < k; p++) {
                    int coeff = (p == k - 1) ? candidate : block[p];
                    sum = (sum + coeff * x_pow) % 257;
                    x_pow = (x_pow * x) % 257;
                }
                if (sum == 256) {
                    has_256 = 1;
                    break;
                }
            }

            if (!has_256) {
                /* Found good candidate, save evaluations */
                for (int x = 1; x <= n; x++) {
                    int sum = 0;
                    int x_pow = 1;
                    for (int p = 0; p < k; p++) {
                        int coeff = (p == k - 1) ? candidate : block[p];
                        sum = (sum + coeff * x_pow) % 257;
                        x_pow = (x_pow * x) % 257;
                    }
                    shadow_buffers[x - 1][block_idx] = (uint8_t)sum;
                }
                /* Write the (possibly adjusted) candidate back into the secret
                   buffer so that Lagrange recovery produces exactly this value.
                   Without this, the k-th pixel of every screened block was
                   recovered as `candidate` while the buffer still held the
                   original pixel — causing ±1/2 artifacts in the output. */
                if (candidate != original_val && start + k - 1 < m) {
                    secret_pixels[start + k - 1] = (uint8_t)candidate;
                }
                break;
            }
        }
    }
    free(block);
    return 0;
}

int recover_image_from_shadows(uint8_t *recovered_pixels, int m, int k, const int *x_coords, uint8_t **shadow_buffers, int num_blocks) {
    int *poly_coeff = (int *)malloc(k * sizeof(int));
    int *final_coeff = (int *)malloc(k * sizeof(int));
    uint8_t *shadow_vals = (uint8_t *)malloc(k);
    if (!poly_coeff || !final_coeff || !shadow_vals) {
        fprintf(stderr, "Error: Falla en la asignacion de memoria.\n");
        if (poly_coeff) free(poly_coeff);
        if (final_coeff) free(final_coeff);
        if (shadow_vals) free(shadow_vals);
        return -1;
    }

    for (int block_idx = 0; block_idx < num_blocks; block_idx++) {
        for (int j = 0; j < k; j++) {
            shadow_vals[j] = shadow_buffers[j][block_idx];
        }

        memset(final_coeff, 0, k * sizeof(int));

        for (int j = 0; j < k; j++) {
            memset(poly_coeff, 0, k * sizeof(int));
            poly_coeff[0] = 1;
            int current_degree = 0;

            for (int i = 0; i < k; i++) {
                if (i != j) {
                    poly_mult_x_minus_c(poly_coeff, current_degree, x_coords[i]);
                    current_degree++;
                }
            }

            int D_j = 1;
            for (int i = 0; i < k; i++) {
                if (i != j) {
                    D_j = modMul(D_j, modSub(x_coords[j], x_coords[i]));
                }
            }
            int D_j_inv = modInverse(D_j);
            int scale = modMul(shadow_vals[j], D_j_inv);

            for (int p = 0; p < k; p++) {
                final_coeff[p] = modAdd(final_coeff[p], modMul(poly_coeff[p], scale));
            }
        }

        int start = block_idx * k;
        for (int p = 0; p < k; p++) {
            if (start + p < m) {
                recovered_pixels[start + p] = (uint8_t)final_coeff[p];
            }
        }
    }

    free(poly_coeff);
    free(final_coeff);
    free(shadow_vals);
    return 0;
}
