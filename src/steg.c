#include "steg.h"

void embed_shadow_bytes_lsb(uint8_t *carrier_pixels, const uint8_t *shadow_bytes, int shadow_len) {
    int carrier_idx = 0;
    for (int i = 0; i < shadow_len; i++) {
        uint8_t b = shadow_bytes[i];
        for (int bit = 7; bit >= 0; bit--) {
            uint8_t val = (b >> bit) & 1;
            carrier_pixels[carrier_idx] = (carrier_pixels[carrier_idx] & 0xFE) | val;
            carrier_idx++;
        }
    }
}

void extract_shadow_bytes_lsb(const uint8_t *carrier_pixels, uint8_t *shadow_bytes, int shadow_len) {
    int carrier_idx = 0;
    for (int i = 0; i < shadow_len; i++) {
        uint8_t b = 0;
        for (int bit = 7; bit >= 0; bit--) {
            uint8_t val = carrier_pixels[carrier_idx] & 1;
            b = (b << 1) | val;
            carrier_idx++;
        }
        shadow_bytes[i] = b;
    }
}

void embed_shadow_bytes_2lsb(uint8_t *carrier_pixels, const uint8_t *shadow_bytes, int shadow_len) {
    int carrier_idx = 0;
    for (int i = 0; i < shadow_len; i++) {
        uint8_t b = shadow_bytes[i];
        
        /* 4 pixels, 2 bits each: MSB first */
        /* Pixel 0: bits 7,6 */
        uint8_t p0_val = (b >> 6) & 3;
        carrier_pixels[carrier_idx] = (carrier_pixels[carrier_idx] & 0xFC) | p0_val;
        carrier_idx++;

        /* Pixel 1: bits 5,4 */
        uint8_t p1_val = (b >> 4) & 3;
        carrier_pixels[carrier_idx] = (carrier_pixels[carrier_idx] & 0xFC) | p1_val;
        carrier_idx++;

        /* Pixel 2: bits 3,2 */
        uint8_t p2_val = (b >> 2) & 3;
        carrier_pixels[carrier_idx] = (carrier_pixels[carrier_idx] & 0xFC) | p2_val;
        carrier_idx++;

        /* Pixel 3: bits 1,0 */
        uint8_t p3_val = b & 3;
        carrier_pixels[carrier_idx] = (carrier_pixels[carrier_idx] & 0xFC) | p3_val;
        carrier_idx++;
    }
}

void extract_shadow_bytes_2lsb(const uint8_t *carrier_pixels, uint8_t *shadow_bytes, int shadow_len) {
    int carrier_idx = 0;
    for (int i = 0; i < shadow_len; i++) {
        uint8_t b = 0;
        
        uint8_t p0_val = carrier_pixels[carrier_idx] & 3;
        b |= (p0_val << 6);
        carrier_idx++;

        uint8_t p1_val = carrier_pixels[carrier_idx] & 3;
        b |= (p1_val << 4);
        carrier_idx++;

        uint8_t p2_val = carrier_pixels[carrier_idx] & 3;
        b |= (p2_val << 2);
        carrier_idx++;

        uint8_t p3_val = carrier_pixels[carrier_idx] & 3;
        b |= p3_val;
        carrier_idx++;

        shadow_bytes[i] = b;
    }
}
