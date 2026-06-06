#ifndef STEG_H
#define STEG_H

#include <stdint.h>

/* Steganography using LSB replacement (MSB of shadow byte first). 
   Each shadow byte uses exactly 8 carrier pixels. */
void embed_shadow_bytes_lsb(uint8_t *carrier_pixels, const uint8_t *shadow_bytes, int shadow_len);
void extract_shadow_bytes_lsb(const uint8_t *carrier_pixels, uint8_t *shadow_bytes, int shadow_len);

/* Steganography using 2-LSB replacement (MSB of shadow byte first). 
   Each shadow byte uses exactly 4 carrier pixels. */
void embed_shadow_bytes_2lsb(uint8_t *carrier_pixels, const uint8_t *shadow_bytes, int shadow_len);
void extract_shadow_bytes_2lsb(const uint8_t *carrier_pixels, uint8_t *shadow_bytes, int shadow_len);

#endif /* STEG_H */
