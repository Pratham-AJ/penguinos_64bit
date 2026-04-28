#ifndef BMP_H
#define BMP_H

#include <stdint.h>
#include "fat16.h"

#pragma pack(push, 1)

typedef struct {
    uint16_t signature;         /* "BM" = 0x4D42 */
    uint32_t file_size;
    uint16_t reserved1;
    uint16_t reserved2;
    uint32_t pixel_data_offset;
} bmp_file_header_t;

typedef struct {
    uint32_t header_size;       /* Usually 40 */
    int32_t  width;
    int32_t  height;
    uint16_t color_planes;      /* Must be 1 */
    uint16_t bits_per_pixel;    /* 1, 4, 8, 16, 24, or 32 */
    uint32_t compression;       /* 0 = no compression */
    uint32_t image_size;
    int32_t  x_pixels_per_meter;
    int32_t  y_pixels_per_meter;
    uint32_t colors_used;
    uint32_t colors_important;
} bmp_info_header_t;

typedef struct {
    bmp_file_header_t file_header;
    bmp_info_header_t info_header;
    uint8_t *pixel_data;        /* Allocated separately */
} bmp_image_t;

#pragma pack(pop)

/*
 * Parse BMP file header
 * Returns 0 on success, -1 on failure
 */
int bmp_parse_header(const uint8_t *data, uint32_t data_size, bmp_image_t *image);

/*
 * Load BMP image from FAT16 filesystem
 * Returns 0 on success, -1 on failure
 */
int bmp_load_from_file(fat16_fs_t *fs, const char *filename, bmp_image_t *image);

/*
 * Free BMP image memory
 */
void bmp_free(bmp_image_t *image);

#endif
