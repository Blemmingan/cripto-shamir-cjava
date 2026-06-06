#ifndef BMP_H
#define BMP_H

#include <stdint.h>

#pragma pack(push, 1)
typedef struct {
    uint16_t bfType;
    uint32_t bfSize;
    uint16_t bfReserved1; /* Random seed (bytes 6-7) */
    uint16_t bfReserved2; /* Shadow number (bytes 8-9) */
    uint32_t bfOffBits;   /* Offset to pixel data */
} BMPHeader;

typedef struct {
    uint32_t biSize;
    int32_t  biWidth;
    int32_t  biHeight;
    uint16_t biPlanes;
    uint16_t biBitCount;
    uint32_t biCompression;
    uint32_t biSizeImage;
    int32_t  biXPelsPerMeter;
    int32_t  biYPelsPerMeter;
    uint32_t biClrUsed;
    uint32_t biClrImportant;
} BMPInfoHeader;
#pragma pack(pop)

typedef struct {
    BMPHeader header;
    BMPInfoHeader infoHeader;
    uint8_t *palette;
    uint32_t paletteSize;
    uint8_t *pixels;
    uint32_t pixelSize;
    int width;
    int height;
} BMPImage;

/* Reads a grayscale 8bpp BMP image from disk. Returns NULL on error. */
BMPImage *read_bmp(const char *filename);

/* Writes a grayscale 8bpp BMP image to disk. Returns 0 on success, -1 on error. */
int write_bmp(const char *filename, const BMPImage *img);

/* Frees all memory allocated for the BMP image. */
void free_bmp(BMPImage *img);

/* Clones a BMP structure (header, palette, size, etc.) but allocates a new, empty pixel buffer. */
BMPImage *copy_bmp_structure(const BMPImage *src);

#endif /* BMP_H */
