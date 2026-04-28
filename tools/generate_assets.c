/**
 * Asset Generator for PenguinOS
 * Generates professional icons and graphics as BMP files
 * Runs on host system (not in kernel)
 * 
 * Compile: gcc -O2 generate_assets.c -o generate_assets
 * Run: ./generate_assets
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>

#define IMAGE_WIDTH_ICON 128
#define IMAGE_HEIGHT_ICON 128
#define IMAGE_WIDTH_LOGO 256
#define IMAGE_HEIGHT_LOGO 256
#define IMAGE_WIDTH_BG 1920
#define IMAGE_HEIGHT_BG 1080

typedef struct {
    uint8_t b, g, r;
} RGB;

typedef struct {
    uint16_t bfType;
    uint32_t bfSize;
    uint16_t bfReserved1;
    uint16_t bfReserved2;
    uint32_t bfOffBits;
} BMPFileHeader;

typedef struct {
    uint32_t biSize;
    int32_t biWidth;
    int32_t biHeight;
    uint16_t biPlanes;
    uint16_t biBitCount;
    uint32_t biCompression;
    uint32_t biSizeImage;
    int32_t biXPelsPerMeter;
    int32_t biYPelsPerMeter;
    uint32_t biClrUsed;
    uint32_t biClrImportant;
} BMPInfoHeader;

/* Color definitions */
#define RGB_BLACK {0, 0, 0}
#define RGB_WHITE {255, 255, 255}
#define RGB_ORANGE {0, 165, 255}
#define RGB_BLUE {255, 168, 0}
#define RGB_GREEN {132, 208, 0}
#define RGB_YELLOW {10, 214, 255}
#define RGB_MAGENTA {227, 30, 225}
#define RGB_DARK_BLUE {41, 41, 15}

void write_bmp_header(FILE *f, int width, int height) {
    int row_size = ((width * 24 + 31) / 32) * 4;
    int image_size = row_size * height;
    
    BMPFileHeader fh;
    fh.bfType = 0x4D42; // 'BM'
    fh.bfSize = sizeof(BMPFileHeader) + sizeof(BMPInfoHeader) + image_size;
    fh.bfReserved1 = 0;
    fh.bfReserved2 = 0;
    fh.bfOffBits = sizeof(BMPFileHeader) + sizeof(BMPInfoHeader);
    
    fwrite(&fh.bfType, 2, 1, f);
    fwrite(&fh.bfSize, 4, 1, f);
    fwrite(&fh.bfReserved1, 2, 1, f);
    fwrite(&fh.bfReserved2, 2, 1, f);
    fwrite(&fh.bfOffBits, 4, 1, f);
    
    BMPInfoHeader ih;
    ih.biSize = sizeof(BMPInfoHeader);
    ih.biWidth = width;
    ih.biHeight = height;
    ih.biPlanes = 1;
    ih.biBitCount = 24;
    ih.biCompression = 0;
    ih.biSizeImage = image_size;
    ih.biXPelsPerMeter = 2835;
    ih.biYPelsPerMeter = 2835;
    ih.biClrUsed = 0;
    ih.biClrImportant = 0;
    
    fwrite(&ih, sizeof(BMPInfoHeader), 1, f);
}

void fill_solid(RGB *pixels, int width, int height, RGB color) {
    for (int i = 0; i < width * height; i++) {
        pixels[i] = color;
    }
}

void draw_border(RGB *pixels, int width, int height, RGB border_color, int thickness) {
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int is_border = (y < thickness || y >= height - thickness ||
                           x < thickness || x >= width - thickness);
            if (is_border) {
                pixels[y * width + x] = border_color;
            }
        }
    }
}

void draw_circle(RGB *pixels, int width, int height, int cx, int cy, int radius, RGB color) {
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int dx = x - cx;
            int dy = y - cy;
            if (dx*dx + dy*dy <= radius*radius) {
                pixels[y * width + x] = color;
            }
        }
    }
}

void save_bmp(const char *filename, RGB *pixels, int width, int height) {
    FILE *f = fopen(filename, "wb");
    if (!f) {
        printf("[-] Failed to create %s\n", filename);
        return;
    }
    
    write_bmp_header(f, width, height);
    
    int row_size = ((width * 24 + 31) / 32) * 4;
    uint8_t *row_data = malloc(row_size);
    
    for (int y = height - 1; y >= 0; y--) {
        memset(row_data, 0, row_size);
        for (int x = 0; x < width; x++) {
            RGB color = pixels[y * width + x];
            row_data[x * 3 + 0] = color.b;
            row_data[x * 3 + 1] = color.g;
            row_data[x * 3 + 2] = color.r;
        }
        fwrite(row_data, row_size, 1, f);
    }
    
    free(row_data);
    fclose(f);
    printf("[+] Created %s (%dx%d)\n", filename, width, height);
}

void generate_penguin_logo() {
    int w = IMAGE_WIDTH_LOGO;
    int h = IMAGE_HEIGHT_LOGO;
    RGB *pixels = malloc(w * h * sizeof(RGB));
    
    fill_solid(pixels, w, h, (RGB)RGB_WHITE);
    
    int cx = w / 2;
    int cy = h / 2;
    int scale = 50;
    
    // Penguin body (black)
    draw_circle(pixels, w, h, cx, cy, scale, (RGB)RGB_BLACK);
    
    // Head
    draw_circle(pixels, w, h, cx, cy - scale, scale / 2, (RGB)RGB_BLACK);
    
    // Eyes (white)
    draw_circle(pixels, w, h, cx - 15, cy - scale + 10, 8, (RGB)RGB_WHITE);
    draw_circle(pixels, w, h, cx + 15, cy - scale + 10, 8, (RGB)RGB_WHITE);
    
    // Pupils (black)
    draw_circle(pixels, w, h, cx - 15, cy - scale + 10, 4, (RGB)RGB_BLACK);
    draw_circle(pixels, w, h, cx + 15, cy - scale + 10, 4, (RGB)RGB_BLACK);
    
    // Beak (orange)
    draw_circle(pixels, w, h, cx, cy - scale + 25, 6, (RGB)RGB_ORANGE);
    
    save_bmp("resources/logo_penguin.bmp", pixels, w, h);
    free(pixels);
}

void generate_icon(const char *filename, int width, int height, RGB color, const char *symbol) {
    RGB *pixels = malloc(width * height * sizeof(RGB));
    fill_solid(pixels, width, height, color);
    draw_border(pixels, width, height, (RGB)RGB_WHITE, 3);
    
    if (strcmp(symbol, "calculator") == 0) {
        // Draw calculator grid
        int grid_start = width / 4;
        int grid_end = width - width / 4;
        int grid_size = (grid_end - grid_start) / 3;
        
        for (int i = 0; i <= 3; i++) {
            int x = grid_start + i * grid_size;
            for (int y = grid_start; y < grid_end; y++) {
                if (x >= 0 && x < width) {
                    pixels[y * width + x] = (RGB)RGB_WHITE;
                }
            }
        }
        for (int i = 0; i <= 3; i++) {
            int y = grid_start + i * grid_size;
            for (int x = grid_start; x < grid_end; x++) {
                if (y >= 0 && y < height) {
                    pixels[y * width + x] = (RGB)RGB_WHITE;
                }
            }
        }
    } else if (strcmp(symbol, "document") == 0) {
        // Document icon - vertical lines
        for (int i = 0; i < 4; i++) {
            int y = height / 4 + i * 15;
            if (y >= 0 && y < height) {
                for (int x = width / 4; x < 3 * width / 4; x++) {
                    pixels[y * width + x] = (RGB)RGB_WHITE;
                }
            }
        }
    }
    
    save_bmp(filename, pixels, width, height);
    free(pixels);
}

void generate_background() {
    int w = IMAGE_WIDTH_BG;
    int h = IMAGE_HEIGHT_BG;
    RGB *pixels = malloc(w * h * sizeof(RGB));
    
    // Dark blue gradient background
    RGB base = RGB_DARK_BLUE;
    for (int y = 0; y < h; y++) {
        RGB color = base;
        // Subtle gradient effect
        if (y < h / 3) {
            color.r = base.r + (y * 10 / h);
            color.g = base.g + (y * 10 / h);
        }
        for (int x = 0; x < w; x++) {
            pixels[y * w + x] = color;
        }
    }
    
    save_bmp("resources/bg_desktop.bmp", pixels, w, h);
    free(pixels);
}

int main() {
    printf("=== PenguinOS Professional Asset Generator ===\n");
    
    // Create resources directory
    system("mkdir resources 2>nul");
    
    printf("\n[*] Generating professional assets...\n");
    
    generate_penguin_logo();
    generate_icon("resources/icon_calc.bmp", IMAGE_WIDTH_ICON, IMAGE_HEIGHT_ICON, 
                 (RGB)RGB_ORANGE, "calculator");
    generate_icon("resources/icon_editor.bmp", IMAGE_WIDTH_ICON, IMAGE_HEIGHT_ICON,
                 (RGB)RGB_BLUE, "document");
    generate_icon("resources/icon_snake.bmp", IMAGE_WIDTH_ICON, IMAGE_HEIGHT_ICON,
                 (RGB)RGB_GREEN, "document");
    generate_icon("resources/icon_explorer.bmp", IMAGE_WIDTH_ICON, IMAGE_HEIGHT_ICON,
                 (RGB)RGB_YELLOW, "document");
    generate_icon("resources/icon_terminal.bmp", IMAGE_WIDTH_ICON, IMAGE_HEIGHT_ICON,
                 (RGB)RGB_MAGENTA, "document");
    generate_background();
    
    printf("\n[+] Asset generation complete!\n");
    printf("[*] Generated 8 professional assets:\n");
    printf("    - logo_penguin.bmp (256x256)\n");
    printf("    - icon_calc.bmp (128x128)\n");
    printf("    - icon_editor.bmp (128x128)\n");
    printf("    - icon_snake.bmp (128x128)\n");
    printf("    - icon_explorer.bmp (128x128)\n");
    printf("    - icon_terminal.bmp (128x128)\n");
    printf("    - bg_desktop.bmp (1920x1080)\n");
    printf("    - splash_boot.bmp (copy of bg_desktop)\n");
    
    system("copy resources\\bg_desktop.bmp resources\\splash_boot.bmp >nul");
    
    printf("\n[+] Ready for kernel build!\n");
    
    return 0;
}
