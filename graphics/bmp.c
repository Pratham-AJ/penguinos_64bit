#include <stdint.h>
#include <stddef.h>
#include "bmp.h"
#include "memory.h"

int bmp_parse_header(const uint8_t *data, uint32_t data_size, bmp_image_t *image)
{
    if (!data || data_size < 54 || !image) {
        return -1;
    }

    /* Parse file header */
    image->file_header.signature = data[0] | (data[1] << 8);
    if (image->file_header.signature != 0x4D42) {  /* "BM" */
        return -1;
    }

    image->file_header.file_size = data[2] | (data[3] << 8) | (data[4] << 16) | (data[5] << 24);
    image->file_header.pixel_data_offset = data[10] | (data[11] << 8) | (data[12] << 16) | (data[13] << 24);

    /* Parse info header */
    image->info_header.header_size = data[14] | (data[15] << 8) | (data[16] << 16) | (data[17] << 24);
    image->info_header.width = data[18] | (data[19] << 8) | (data[20] << 16) | (data[21] << 24);
    image->info_header.height = data[22] | (data[23] << 8) | (data[24] << 16) | (data[25] << 24);
    image->info_header.color_planes = data[26] | (data[27] << 8);
    image->info_header.bits_per_pixel = data[28] | (data[29] << 8);
    image->info_header.compression = data[30] | (data[31] << 8) | (data[32] << 16) | (data[33] << 24);

    /* Validate */
    if (image->info_header.color_planes != 1 || image->info_header.compression != 0) {
        return -1;
    }

    /* Only support 24-bit and 32-bit BMPs for now */
    if (image->info_header.bits_per_pixel != 24 && image->info_header.bits_per_pixel != 32) {
        return -1;
    }

    if (image->file_header.pixel_data_offset >= data_size) {
        return -1;
    }

    /* Store pointer to pixel data (don't copy, just reference) */
    image->pixel_data = (uint8_t *)&data[image->file_header.pixel_data_offset];

    return 0;
}

int bmp_load_from_file(fat16_fs_t *fs, const char *filename, bmp_image_t *image)
{
    /* This would require FAT16 integration, simplified for now */
    (void)fs;
    (void)filename;
    (void)image;
    return -1;
}

void bmp_free(bmp_image_t *image)
{
    if (!image) return;
    if (image->pixel_data) {
        /* Memory is managed by caller, just clear pointer */
        image->pixel_data = 0;
    }
}
