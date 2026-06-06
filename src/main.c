#include "bmp.h"
#include "permutation.h"
#include "shamir.h"
#include "steg.h"
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

void print_usage(void) {
    printf("Usage:\n");
    printf("  visualSSS -d -secret <image.bmp> -k <number> [-n <number>] [-dir <directory>]\n");
    printf("  visualSSS -r -secret <output.bmp> -k <number> [-n <number>] [-dir <directory>]\n");
}

int is_bmp_file(const char *filename) {
    int len = strlen(filename);
    if (len < 4)
        return 0;
    const char *ext = filename + len - 4;
    return (strcasecmp(ext, ".bmp") == 0);
}

uint16_t generate_seed(void) {
    uint16_t seed = 0;
    FILE *f = fopen("/dev/urandom", "rb");
    if (f) {
        if (fread(&seed, sizeof(seed), 1, f) != 1) {
            seed = (uint16_t)(time(NULL) ^ getpid());
        }
        fclose(f);
    } else {
        seed = (uint16_t)(time(NULL) ^ getpid());
    }
    return seed;
}

int main(int argc, char **argv) {
    if (argc < 6) {
        print_usage();
        return EXIT_FAILURE;
    }

    int mode = 0; /* 1 = distribute, 2 = recover */
    if (strcmp(argv[1], "-d") == 0) {
        mode = 1;
    } else if (strcmp(argv[1], "-r") == 0) {
        mode = 2;
    } else {
        fprintf(stderr, "Error: First parameter must be -d or -r.\n");
        print_usage();
        return EXIT_FAILURE;
    }

    if (strcmp(argv[2], "-secret") != 0) {
        fprintf(stderr, "Error: Second parameter must be -secret.\n");
        print_usage();
        return EXIT_FAILURE;
    }

    const char *secret_path = argv[3];

    if (strcmp(argv[4], "-k") != 0) {
        fprintf(stderr, "Error: Fourth parameter must be -k.\n");
        print_usage();
        return EXIT_FAILURE;
    }

    char *k_endptr;
    long k_val = strtol(argv[5], &k_endptr, 10);
    if (*k_endptr != '\0' || argv[5][0] == '\0') {
        fprintf(stderr, "Error: Invalid number format for -k.\n");
        print_usage();
        return EXIT_FAILURE;
    }
    int k = (int)k_val;
    if (k < 2 || k > 10) {
        fprintf(stderr, "Error: k must be between 2 and 10.\n");
        print_usage();
        return EXIT_FAILURE;
    }

    int n = -1;
    const char *dir_path = ".";

    int arg_idx = 6;
    while (arg_idx < argc) {
        if (strcmp(argv[arg_idx], "-n") == 0) {
            if (arg_idx + 1 >= argc) {
                fprintf(stderr, "Error: Missing value for -n.\n");
                print_usage();
                return EXIT_FAILURE;
            }
            char *n_endptr;
            long n_val = strtol(argv[arg_idx + 1], &n_endptr, 10);
            if (*n_endptr != '\0' || argv[arg_idx + 1][0] == '\0') {
                fprintf(stderr, "Error: Invalid number format for -n.\n");
                print_usage();
                return EXIT_FAILURE;
            }
            n = (int)n_val;
            arg_idx += 2;
        } else if (strcmp(argv[arg_idx], "-dir") == 0) {
            if (arg_idx + 1 >= argc) {
                fprintf(stderr, "Error: Missing value for -dir.\n");
                print_usage();
                return EXIT_FAILURE;
            }
            dir_path = argv[arg_idx + 1];
            arg_idx += 2;
        } else {
            fprintf(stderr, "Error: Unexpected parameter '%s'.\n", argv[arg_idx]);
            print_usage();
            return EXIT_FAILURE;
        }
    }

    if (mode == 1) { /* Distribute */
        BMPImage *secret_img = read_bmp(secret_path);
        if (!secret_img) {
            fprintf(stderr, "Error: Could not read secret image '%s' or it is not a valid 8bpp BMP.\n", secret_path);
            return EXIT_FAILURE;
        }

        int m = secret_img->pixelSize;
        int num_blocks;
        int shadow_len;

        if (k == 8) {
            num_blocks = (m + 7) / 8;
            shadow_len = num_blocks;
        } else {
            num_blocks = (m + 8 + k - 1) / k;
            shadow_len = num_blocks;
        }

        /* Scan directory for valid carriers */
        DIR *dir = opendir(dir_path);
        if (!dir) {
            fprintf(stderr, "Error: Could not open directory '%s'.\n", dir_path);
            free_bmp(secret_img);
            return EXIT_FAILURE;
        }

        char **carrier_paths = (char **)malloc(256 * sizeof(char *));
        if (!carrier_paths) {
            fprintf(stderr, "Error: Falla en la asignacion de memoria.\n");
            closedir(dir);
            free_bmp(secret_img);
            return EXIT_FAILURE;
        }
        int carrier_count = 0;

        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            if (is_bmp_file(entry->d_name)) {
                char full_path[1024];
                snprintf(full_path, sizeof(full_path), "%s/%s", dir_path, entry->d_name);

                BMPImage *carrier = read_bmp(full_path);
                if (carrier) {
                    int valid = 0;
                    if (k == 8) {
                        if (carrier->width == secret_img->width && carrier->height == secret_img->height) {
                            valid = 1;
                        }
                    } else {
                        if (carrier->pixelSize >= (uint32_t)(shadow_len * 4)) {
                            valid = 1;
                        }
                    }
                    free_bmp(carrier);

                    if (valid) {
                        carrier_paths[carrier_count] = strdup(full_path);
                        carrier_count++;
                        if (carrier_count >= 256)
                            break;
                    }
                }
            }
        }
        closedir(dir);

        if (n == -1) {
            n = carrier_count;
        }

        if (n < k) {
            fprintf(stderr, "Error: n (%d) cannot be less than k (%d).\n", n, k);
            for (int i = 0; i < carrier_count; i++)
                free(carrier_paths[i]);
            free(carrier_paths);
            free_bmp(secret_img);
            return EXIT_FAILURE;
        }

        if (carrier_count < n) {
            fprintf(stderr, "Error: Found only %d valid carriers in '%s', but n=%d is required.\n", carrier_count, dir_path, n);
            for (int i = 0; i < carrier_count; i++)
                free(carrier_paths[i]);
            free(carrier_paths);
            free_bmp(secret_img);
            return EXIT_FAILURE;
        }

        uint16_t seed_val = generate_seed();

        uint8_t *secret_data = NULL;
        int secret_data_len = 0;

        if (k == 8) {
            secret_data_len = m;
            secret_data = (uint8_t *)malloc(secret_data_len);
            if (secret_data) {
                memcpy(secret_data, secret_img->pixels, secret_data_len);
                permute_pixels(secret_data, secret_data_len, seed_val);
            }
        } else {
            secret_data_len = m + 8;
            secret_data = (uint8_t *)malloc(secret_data_len);
            if (secret_data) {
                uint32_t w = secret_img->width;
                uint32_t h = secret_img->height;
                memcpy(secret_data, &w, 4);
                memcpy(secret_data + 4, &h, 4);
                memcpy(secret_data + 8, secret_img->pixels, m);
                permute_pixels(secret_data, secret_data_len, seed_val);
            }
        }

        if (!secret_data) {
            fprintf(stderr, "Error: Falla en la asignacion de memoria.\n");
            for (int i = 0; i < carrier_count; i++)
                free(carrier_paths[i]);
            free(carrier_paths);
            free_bmp(secret_img);
            return EXIT_FAILURE;
        }

        uint8_t **shadow_buffers = (uint8_t **)malloc(n * sizeof(uint8_t *));
        if (shadow_buffers) {
            for (int i = 0; i < n; i++) {
                shadow_buffers[i] = (uint8_t *)malloc(shadow_len);
                if (!shadow_buffers[i]) {
                    for (int j = 0; j < i; j++)
                        free(shadow_buffers[j]);
                    free(shadow_buffers);
                    shadow_buffers = NULL;
                    break;
                }
            }
        }

        if (!shadow_buffers) {
            fprintf(stderr, "Error: Falla en la asignacion de memoria.\n");
            free(secret_data);
            for (int i = 0; i < carrier_count; i++)
                free(carrier_paths[i]);
            free(carrier_paths);
            free_bmp(secret_img);
            return EXIT_FAILURE;
        }

        if (split_image_to_shadows(secret_data, secret_data_len, k, n, shadow_buffers, num_blocks) < 0) {
            for (int i = 0; i < n; i++)
                free(shadow_buffers[i]);
            free(shadow_buffers);
            free(secret_data);
            for (int i = 0; i < carrier_count; i++)
                free(carrier_paths[i]);
            free(carrier_paths);
            free_bmp(secret_img);
            return EXIT_FAILURE;
        }

        for (int i = 0; i < n; i++) {
            BMPImage *carrier = read_bmp(carrier_paths[i]);
            if (!carrier) {
                fprintf(stderr, "Error: Could not reread carrier '%s'.\n", carrier_paths[i]);
                continue;
            }

            carrier->header.bfReserved1 = seed_val;
            carrier->header.bfReserved2 = (uint16_t)(i + 1);

            if (k == 8) {
                embed_shadow_bytes_lsb(carrier->pixels, shadow_buffers[i], shadow_len);
            } else {
                embed_shadow_bytes_2lsb(carrier->pixels, shadow_buffers[i], shadow_len);
            }

            if (write_bmp(carrier_paths[i], carrier) != 0) {
                fprintf(stderr, "Error: Could not write shadow to '%s'.\n", carrier_paths[i]);
            }
            free_bmp(carrier);
        }

        for (int i = 0; i < n; i++) {
            free(shadow_buffers[i]);
        }
        free(shadow_buffers);
        free(secret_data);
        for (int i = 0; i < carrier_count; i++)
            free(carrier_paths[i]);
        free(carrier_paths);
        free_bmp(secret_img);

        printf("Successfully distributed secret into %d shadows in '%s'.\n", n, dir_path);
    } else { /* Recover */
        DIR *dir = opendir(dir_path);
        if (!dir) {
            fprintf(stderr, "Error: Could not open directory '%s'.\n", dir_path);
            return EXIT_FAILURE;
        }

        char **shadow_paths = (char **)malloc(256 * sizeof(char *));
        int *shadow_nums = (int *)malloc(256 * sizeof(int));
        if (!shadow_paths || !shadow_nums) {
            fprintf(stderr, "Error: Falla en la asignacion de memoria.\n");
            if (shadow_paths)
                free(shadow_paths);
            if (shadow_nums)
                free(shadow_nums);
            closedir(dir);
            return EXIT_FAILURE;
        }

        int shadow_count = 0;

        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            if (is_bmp_file(entry->d_name)) {
                char full_path[1024];
                snprintf(full_path, sizeof(full_path), "%s/%s", dir_path, entry->d_name);

                BMPImage *img = read_bmp(full_path);
                if (img) {
                    int sh_num = img->header.bfReserved2;
                    if (sh_num >= 1 && sh_num <= 10) {
                        int exists = 0;
                        for (int i = 0; i < shadow_count; i++) {
                            if (shadow_nums[i] == sh_num) {
                                exists = 1;
                                break;
                            }
                        }
                        if (!exists) {
                            shadow_paths[shadow_count] = strdup(full_path);
                            shadow_nums[shadow_count] = sh_num;
                            shadow_count++;
                            if (shadow_count >= 256) {
                                free_bmp(img);
                                break;
                            }
                        }
                    }
                    free_bmp(img);
                }
            }
        }
        closedir(dir);

        if (shadow_count < k) {
            fprintf(stderr, "Error: Found only %d valid shadows in '%s', but k=%d is required.\n", shadow_count, dir_path, k);
            for (int i = 0; i < shadow_count; i++)
                free(shadow_paths[i]);
            free(shadow_paths);
            free(shadow_nums);
            return EXIT_FAILURE;
        }

        /* Sort selected shadows by shadow number */
        for (int i = 0; i < k - 1; i++) {
            for (int j = i + 1; j < k; j++) {
                if (shadow_nums[i] > shadow_nums[j]) {
                    int tmp_num = shadow_nums[i];
                    shadow_nums[i] = shadow_nums[j];
                    shadow_nums[j] = tmp_num;

                    char *tmp_path = shadow_paths[i];
                    shadow_paths[i] = shadow_paths[j];
                    shadow_paths[j] = tmp_path;
                }
            }
        }

        BMPImage *first_shadow = read_bmp(shadow_paths[0]);
        if (!first_shadow) {
            fprintf(stderr, "Error: Could not read shadow '%s'.\n", shadow_paths[0]);
            for (int i = 0; i < shadow_count; i++)
                free(shadow_paths[i]);
            free(shadow_paths);
            free(shadow_nums);
            return EXIT_FAILURE;
        }

        uint16_t seed_val = first_shadow->header.bfReserved1;

        int shadow_len = 0;
        int m_secret = 0;
        int w_secret = 0;
        int h_secret = 0;

        if (k == 8) {
            m_secret = first_shadow->pixelSize;
            w_secret = first_shadow->width;
            h_secret = first_shadow->height;
            shadow_len = (m_secret + 7) / 8;
        } else {
            shadow_len = first_shadow->pixelSize / 4;
        }

        uint8_t **shadow_buffers = (uint8_t **)malloc(k * sizeof(uint8_t *));
        if (shadow_buffers) {
            for (int i = 0; i < k; i++) {
                shadow_buffers[i] = (uint8_t *)malloc(shadow_len);
                if (!shadow_buffers[i]) {
                    for (int j = 0; j < i; j++)
                        free(shadow_buffers[j]);
                    free(shadow_buffers);
                    shadow_buffers = NULL;
                    break;
                }

                BMPImage *shadow_img = read_bmp(shadow_paths[i]);
                if (!shadow_img) {
                    fprintf(stderr, "Error: Could not read shadow '%s'.\n", shadow_paths[i]);
                    for (int j = 0; j <= i; j++)
                        free(shadow_buffers[j]);
                    free(shadow_buffers);
                    free_bmp(first_shadow);
                    for (int j = 0; j < shadow_count; j++)
                        free(shadow_paths[j]);
                    free(shadow_paths);
                    free(shadow_nums);
                    return EXIT_FAILURE;
                }

                if (k == 8) {
                    extract_shadow_bytes_lsb(shadow_img->pixels, shadow_buffers[i], shadow_len);
                } else {
                    extract_shadow_bytes_2lsb(shadow_img->pixels, shadow_buffers[i], shadow_len);
                }
                free_bmp(shadow_img);
            }
        }

        if (!shadow_buffers) {
            fprintf(stderr, "Error: Falla en la asignacion de memoria.\n");
            free_bmp(first_shadow);
            for (int i = 0; i < shadow_count; i++)
                free(shadow_paths[i]);
            free(shadow_paths);
            free(shadow_nums);
            return EXIT_FAILURE;
        }

        int secret_data_len = shadow_len * k;
        uint8_t *secret_data = (uint8_t *)malloc(secret_data_len);
        if (!secret_data) {
            fprintf(stderr, "Error: Falla en la asignacion de memoria.\n");
            free_bmp(first_shadow);
            for (int i = 0; i < k; i++)
                free(shadow_buffers[i]);
            free(shadow_buffers);
            for (int i = 0; i < shadow_count; i++)
                free(shadow_paths[i]);
            free(shadow_paths);
            free(shadow_nums);
            return EXIT_FAILURE;
        }

        if (recover_image_from_shadows(secret_data, secret_data_len, k, shadow_nums, shadow_buffers, shadow_len) < 0) {
            free(secret_data);
            free_bmp(first_shadow);
            for (int i = 0; i < k; i++)
                free(shadow_buffers[i]);
            free(shadow_buffers);
            for (int i = 0; i < shadow_count; i++)
                free(shadow_paths[i]);
            free(shadow_paths);
            free(shadow_nums);
            return EXIT_FAILURE;
        }

        /* Use the true pixel count (m_secret for k==8, secret_data_len for k!=8)
           so the XOR stream length matches exactly what was used during distribution.
           secret_data_len may be padded up to the next multiple of k, so using it
           here would advance the LCG further than distribution did, corrupting the
           last partial block's real pixels after un-XOR. */
        int unpermute_len = (k == 8) ? m_secret : secret_data_len;
        unpermute_pixels(secret_data, unpermute_len, seed_val);

        uint8_t *recovered_pixels = NULL;
        int recovered_pixel_size = 0;

        if (k == 8) {
            recovered_pixel_size = m_secret;
            recovered_pixels = (uint8_t *)malloc(recovered_pixel_size);
            if (recovered_pixels) {
                memcpy(recovered_pixels, secret_data, recovered_pixel_size);
            }
        } else {
            uint32_t w = 0, h = 0;
            memcpy(&w, secret_data, 4);
            memcpy(&h, secret_data + 4, 4);
            w_secret = w;
            h_secret = h;

            int rowSize = ((w_secret + 3) / 4) * 4;
            recovered_pixel_size = rowSize * h_secret;
            recovered_pixels = (uint8_t *)malloc(recovered_pixel_size);
            if (recovered_pixels) {
                memcpy(recovered_pixels, secret_data + 8, recovered_pixel_size);
            }
        }

        if (!recovered_pixels) {
            fprintf(stderr, "Error: Falla en la asignacion de memoria.\n");
            free(secret_data);
            free_bmp(first_shadow);
            for (int i = 0; i < k; i++)
                free(shadow_buffers[i]);
            free(shadow_buffers);
            for (int i = 0; i < shadow_count; i++)
                free(shadow_paths[i]);
            free(shadow_paths);
            free(shadow_nums);
            return EXIT_FAILURE;
        }

        BMPImage *output_img = copy_bmp_structure(first_shadow);
        if (!output_img) {
            fprintf(stderr, "Error: Could not clone structure for output image.\n");
            free(recovered_pixels);
            free(secret_data);
            free_bmp(first_shadow);
            for (int i = 0; i < k; i++)
                free(shadow_buffers[i]);
            free(shadow_buffers);
            for (int i = 0; i < shadow_count; i++)
                free(shadow_paths[i]);
            free(shadow_paths);
            free(shadow_nums);
            return EXIT_FAILURE;
        }

        output_img->infoHeader.biWidth = w_secret;
        output_img->infoHeader.biHeight = h_secret;
        output_img->width = w_secret;
        output_img->height = h_secret;

        int rowSize = ((w_secret + 3) / 4) * 4;
        output_img->pixelSize = rowSize * h_secret;
        output_img->infoHeader.biSizeImage = output_img->pixelSize;
        output_img->header.bfSize = output_img->header.bfOffBits + output_img->pixelSize;

        output_img->header.bfReserved1 = 0;
        output_img->header.bfReserved2 = 0;

        free(output_img->pixels);
        output_img->pixels = recovered_pixels;

        if (write_bmp(secret_path, output_img) != 0) {
            fprintf(stderr, "Error: Could not write recovered secret image to '%s'.\n", secret_path);
            free_bmp(output_img);
            free(secret_data);
            free_bmp(first_shadow);
            for (int i = 0; i < k; i++)
                free(shadow_buffers[i]);
            free(shadow_buffers);
            for (int i = 0; i < shadow_count; i++)
                free(shadow_paths[i]);
            free(shadow_paths);
            free(shadow_nums);
            return EXIT_FAILURE;
        }

        printf("Successfully recovered secret image '%s' from %d shadows.\n", secret_path, k);

        free_bmp(output_img);
        free_bmp(first_shadow);
        free(secret_data);
        for (int i = 0; i < k; i++) {
            free(shadow_buffers[i]);
        }
        free(shadow_buffers);
        for (int i = 0; i < shadow_count; i++)
            free(shadow_paths[i]);
        free(shadow_paths);
        free(shadow_nums);
    }

    return EXIT_SUCCESS;
}
