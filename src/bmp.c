#include "bmp.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

BMPImage *read_bmp(const char *filename) {
    FILE *f = fopen(filename, "rb");
    if (!f) {
        return NULL;
    }

    BMPImage *img = (BMPImage *)malloc(sizeof(BMPImage));
    if (!img) {
        fprintf(stderr, "Error: Falla en la asignacion de memoria.\n");
        fclose(f);
        return NULL;
    }
    memset(img, 0, sizeof(BMPImage));

    if (fread(&img->header, sizeof(BMPHeader), 1, f) != 1) {
        fclose(f);
        free(img);
        return NULL;
    }

    if (img->header.bfType != 0x4D42) { /* "BM" */
        fclose(f);
        free(img);
        return NULL;
    }

    if (fread(&img->infoHeader, sizeof(BMPInfoHeader), 1, f) != 1) {
        fclose(f);
        free(img);
        return NULL;
    }

    if (img->infoHeader.biBitCount != 8) {
        fclose(f);
        free(img);
        return NULL;
    }

    img->width = img->infoHeader.biWidth < 0 ? -img->infoHeader.biWidth : img->infoHeader.biWidth;
    img->height = img->infoHeader.biHeight < 0 ? -img->infoHeader.biHeight : img->infoHeader.biHeight;

    /* Palette size */
    img->paletteSize = img->header.bfOffBits - 54;
    if (img->paletteSize > 0) {
        img->palette = (uint8_t *)malloc(img->paletteSize);
        if (!img->palette) {
            fprintf(stderr, "Error: Falla en la asignacion de memoria.\n");
            fclose(f);
            free(img);
            return NULL;
        }
        if (fread(img->palette, 1, img->paletteSize, f) != img->paletteSize) {
            fclose(f);
            free(img->palette);
            free(img);
            return NULL;
        }
    }

    /* Seek to pixel offset just to be safe */
    fseek(f, img->header.bfOffBits, SEEK_SET);

    /* Pixel data size */
    long current_pos = ftell(f);
    fseek(f, 0, SEEK_END);
    long file_size = ftell(f);
    fseek(f, current_pos, SEEK_SET);

    img->pixelSize = file_size - img->header.bfOffBits;
    img->pixels = (uint8_t *)malloc(img->pixelSize);
    if (!img->pixels) {
        fprintf(stderr, "Error: Falla en la asignacion de memoria.\n");
        fclose(f);
        if (img->palette)
            free(img->palette);
        free(img);
        return NULL;
    }

    if (fread(img->pixels, 1, img->pixelSize, f) != img->pixelSize) {
        fclose(f);
        free(img->pixels);
        if (img->palette)
            free(img->palette);
        free(img);
        return NULL;
    }

    fclose(f);
    return img;
}

int write_bmp(const char *filename, const BMPImage *img) {
    FILE *f = fopen(filename, "wb");
    if (!f) {
        return -1;
    }

    if (fwrite(&img->header, sizeof(BMPHeader), 1, f) != 1) {
        fclose(f);
        return -1;
    }

    if (fwrite(&img->infoHeader, sizeof(BMPInfoHeader), 1, f) != 1) {
        fclose(f);
        return -1;
    }

    if (img->paletteSize > 0 && img->palette) {
        if (fwrite(img->palette, 1, img->paletteSize, f) != img->paletteSize) {
            fclose(f);
            return -1;
        }
    }

    /* Ensure we write pixels at the correct offset */
    long current_offset = ftell(f);
    if (current_offset < (long)img->header.bfOffBits) {
        long padding_needed = (long)img->header.bfOffBits - current_offset;
        uint8_t *pad = (uint8_t *)calloc(padding_needed, 1);
        if (!pad) {
            fprintf(stderr, "Error: Falla en la asignacion de memoria.\n");
            fclose(f);
            return -1;
        }
        fwrite(pad, 1, padding_needed, f);
        free(pad);
    }

    if (fwrite(img->pixels, 1, img->pixelSize, f) != img->pixelSize) {
        fclose(f);
        return -1;
    }

    fclose(f);
    return 0;
}

void free_bmp(BMPImage *img) {
    if (img) {
        if (img->palette)
            free(img->palette);
        if (img->pixels)
            free(img->pixels);
        free(img);
    }
}

BMPImage *copy_bmp_structure(const BMPImage *src) {
    BMPImage *dst = (BMPImage *)malloc(sizeof(BMPImage));
    if (!dst) {
        fprintf(stderr, "Error: Falla en la asignacion de memoria.\n");
        return NULL;
    }
    memcpy(dst, src, sizeof(BMPImage));

    if (src->paletteSize > 0 && src->palette) {
        dst->palette = (uint8_t *)malloc(src->paletteSize);
        if (!dst->palette) {
            fprintf(stderr, "Error: Falla en la asignacion de memoria.\n");
            free(dst);
            return NULL;
        }
        memcpy(dst->palette, src->palette, src->paletteSize);
    } else {
        dst->palette = NULL;
    }

    dst->pixels = (uint8_t *)malloc(src->pixelSize);
    if (!dst->pixels) {
        fprintf(stderr, "Error: Falla en la asignacion de memoria.\n");
        if (dst->palette)
            free(dst->palette);
        free(dst);
        return NULL;
    }
    memset(dst->pixels, 0, src->pixelSize);

    return dst;
}
