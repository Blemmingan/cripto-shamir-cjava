#include "permutation.h"

static int64_t g_seed;

void setSeed(int64_t s) {
    g_seed = (s ^ 0x5DEECE66DL) & ((1LL << 48) - 1);
}

uint8_t nextChar(void) {
    g_seed = (g_seed * 0x5DEECE66DL + 0xBL) & ((1LL << 48) - 1);
    return (uint8_t)(g_seed >> 40);
}

void permute_pixels(uint8_t *pixels, int m, uint16_t seed_val) {
    setSeed(seed_val);
    for (int i = 0; i < m; i++) {
        uint8_t r = nextChar();
        pixels[i] ^= r;
    }
}

void unpermute_pixels(uint8_t *pixels, int m, uint16_t seed_val) {
    /* Since XOR is symmetric, unpermuting is identical to permuting. */
    permute_pixels(pixels, m, seed_val);
}
