# visualSSS - Secret Image Sharing with Steganography

`visualSSS` is a command-line C application implemented for the *Criptografía y Seguridad* course at ITBA. It implements the polynomial-based (k, n) secret image sharing scheme described in the paper *"An Efficient Secret Image Sharing Scheme"* by Luang-Shyr Wu and Tsung-Ming Lo, embedding shadow bytes steganographically into grayscale 8bpp BMP carrier images.

## Features

- **Strict CLI parsing**: Sequential parameter order validated exactly as defined in the course specification.
- **GF(257) Shamir Secret Sharing**: Computations are performed in integer arithmetic modulo 257.
- **Robust Lagrange Interpolation**: Solves the polynomial coefficients algebraically to perfectly reconstruct original pixels.
- **Java-equivalent 48-bit LCG**: Implements the exact LCG random scrambling stream specified in the annex PDF `Tabla de Permutación de Implementación.pdf`.
- **Pixel Screening**: Eliminates the modular overflow edge case (resulting evaluations of 256) by slightly adapting pixel values ($\pm 1$ or $\pm 2$), achieving 100% lossless, noise-free image reconstruction.
- **LSB & 2-LSB Steganography**: Standard 1-bit LSB embedding for $k=8$, and custom 2-bit LSB embedding for $k \ne 8$.

---

## Build Instructions

Compile the program on standard Linux (`pampero.itba.edu.ar`) using the provided `Makefile`:

```bash
make
```

This generates the final binary `visualSSS`. To clean compilation artifacts, run:

```bash
make clean
```

---

## Program Interface & Usage

### 1. Distribute a secret image into shadows
```bash
./visualSSS -d -secret <image.bmp> -k <number> [-n <number>] [-dir <directory>]
```

### 2. Recover a secret image from shadows
```bash
./visualSSS -r -secret <output.bmp> -k <number> [-n <number>] [-dir <directory>]
```

---

## Exact Specification Examples

Here are the 4 standard execution examples from the ITBA assignment:

1. **Ocultar la imagen "clave.bmp", en un esquema (2, 4) buscando imágenes en el directorio "varias"**:
   ```bash
   ./visualSSS -d -secret clave.bmp -k 2 -n 4 -dir varias
   ```

2. **Ocultar la imagen "clave.bmp", en un esquema que use k = 3 buscando imágenes en el directorio actual**:
   ```bash
   ./visualSSS -d -secret clave.bmp -k 3
   ```

3. **Recuperar la imagen "secreta.bmp", en un esquema (2, 4) buscando imágenes en el directorio "varias"**:
   ```bash
   ./visualSSS -r -secret secreta.bmp -k 2 -n 4 -dir varias
   ```

4. **Recuperar la imagen "secreta.bmp", en un esquema que use k = 3 buscando imágenes en el directorio actual**:
   ```bash
   ./visualSSS -r -secret secreta.bmp -k 3
   ```

---

## Carrier Image Requirements

### Primary Case: $k = 8$
- **Resolution**: Carrier images must have the exact same width and height as the secret image.
- **Bit depth**: Grayscale 8 bits per pixel (8bpp) BMPs.
- **Steganography**: **LSB replacement** (1 bit per pixel). Each shadow byte requires exactly 8 carrier pixels.
- **Total capacity**: A carrier image of size $m$ pixels can store exactly $m/8$ shadow bytes, fitting a secret image of size $m$ perfectly.

### General Case: $k \neq 8$
- **Resolution**: Carrier images must have a pixel size of at least:
  $$\text{Carrier Pixels} \ge \left\lceil \frac{m + 8}{k} \right\rceil \times 4$$
  Where $m$ is the secret image pixel size (including row padding).
- **Bit depth**: Grayscale 8 bits per pixel (8bpp) BMPs.
- **Steganography**: **2-LSB replacement** (2 bits per pixel). Each shadow byte requires exactly 4 carrier pixels.

---

## Design Decisions ($k \neq 8$ Case)

1. **Self-Contained Dimension Reconstruction**:
   To make recovery entirely independent of the carrier size (as carriers can be arbitrarily larger than the secret image), we **prepend the secret image's width and height** (4 bytes each, 8 bytes total) to the pixel sequence during distribution. This ensures that when the secret data is recovered, we can update the output BMP's header width and height to match the original secret image exactly, avoiding any distortion.
   
2. **2-LSB replacement**:
   By using 2-LSB replacement (MSB first) for $k \ne 8$, we double the embedding capacity per pixel, reducing the carrier size requirement by half (each shadow byte takes only 4 carrier pixels instead of 8).

3. **XOR Scrambling**:
   The 48-bit Java-equivalent LCG is utilized to generate a stream $R$ of $m$ bytes. We apply a **byte-wise XOR** ($P'_i = P_i \oplus R_i$) to scramble the pixel sequence before polynomial evaluation. XOR is symmetric, secure, and preserves perfectly exact values upon reversing.

---

## Reproducing the Paris Experiment

This section documents how to distribute and recover a secret grayscale BMP image (e.g., a photo of Paris) using the provided 8 carrier images in `test/`.

### Prerequisites

- A grayscale 8bpp BMP secret image, e.g., `Paris.bmp`, with the **same resolution** as the carrier images in `test/` (required for $k = 8$).
- The 8 carrier images already present in `test/`: `Albertssd.bmp`, `Alfredssd.bmp`, `Audreyssd.bmp`, `Evassd.bmp`, `Facundossd.bmp`, `Gustavossd.bmp`, `Jamesssd.bmp`, `Marilynssd.bmp`.
- A compiled `visualSSS` binary (`make`).

### Step 1 — Distribute

Split `Paris.bmp` into 8 shadows, embedding each shadow steganographically (LSB, 1-bit) into the carrier images inside `test/`:

```bash
./visualSSS -d -secret Paris.bmp -k 8 -dir test
```

Expected output:
```
Successfully distributed secret into 8 shadows in 'test'.
```

The 8 carrier BMPs in `test/` are **modified in-place** — their LSBs now carry the shadow data, and their BMP reserved header fields store the permutation seed and shadow index.

### Step 2 — Recover

Reconstruct the secret image from all 8 shadows:

```bash
./visualSSS -r -secret output.bmp -k 8 -dir test
```

Expected output:
```
Successfully recovered secret image 'output.bmp' from 8 shadows.
```

The recovered image is written to `output.bmp` in the current directory.

### Step 3 — Verify

Compare `output.bmp` with the original `Paris.bmp`:

```bash
cmp Paris.bmp output.bmp && echo "Identical" || echo "Differences found"
```

After applying the pixel-screening fix described below, this should report **Identical**.

---
