#include <stdint.h>
#include <string.h>
#include "fb.h"
#include "font.h"
#include "logo_data.h"
#include "heap.h"

framebuffer_t fb;

/* Double-buffering support */
static uint8_t *fb_backbuffer = NULL;
static uint32_t fb_backbuffer_size = 0;
static uint8_t fb_double_buffer_enabled = 0;

static void fb_delay(volatile uint32_t cycles)
{
    while (cycles--) {
        __asm__ volatile ("nop");
    }
}

void fb_init(uint64_t addr, uint32_t width, uint32_t height,
             uint32_t pitch, uint8_t bpp)
{
    fb.addr   = (uint8_t *)(uintptr_t)addr;
    fb.width  = width;
    fb.height = height;
    fb.pitch  = pitch;
    fb.bpp    = bpp;
    
    /* Initialize double-buffer if not already done */
    if (!fb_backbuffer && width > 0 && height > 0) {
        fb_backbuffer_size = height * pitch;
        fb_backbuffer = (uint8_t *)kmalloc(fb_backbuffer_size);
        if (fb_backbuffer) {
            fb_double_buffer_enabled = 1;
        }
    }
}

/* Enable/disable double buffering */
void fb_set_double_buffer(uint8_t enable)
{
    fb_double_buffer_enabled = enable;
}

/* Get active drawing surface */
static uint8_t* fb_get_surface(void)
{
    return fb_double_buffer_enabled ? fb_backbuffer : fb.addr;
}

/* Copy backbuffer to frontbuffer (VSYNC-safe) */
void fb_swap_buffers(void)
{
    if (!fb_double_buffer_enabled || !fb_backbuffer) return;
    
    uint32_t bytes_per_pixel = fb.bpp / 8;
    uint32_t row_size = fb.width * bytes_per_pixel;
    
    for (uint32_t y = 0; y < fb.height; y++) {
        uint8_t *src = fb_backbuffer + y * fb.pitch;
        uint8_t *dst = fb.addr + y * fb.pitch;
        
        /* Use memcpy for faster bulk transfer */
        for (uint32_t x = 0; x < row_size; x += 4) {
            if (x + 4 <= row_size) {
                *(uint32_t *)(&dst[x]) = *(uint32_t *)(&src[x]);
            } else {
                dst[x] = src[x];
            }
        }
    }
}

void fb_put_pixel(uint32_t x, uint32_t y, uint32_t color)
{
    if (x >= fb.width || y >= fb.height) return;
   
    uint32_t bytes_per_pixel = fb.bpp / 8;
    uint8_t *surface = fb_get_surface();
    uint8_t *pixel = surface + y * fb.pitch + x * bytes_per_pixel;

    pixel[0] =  color        & 0xFF;   /* B */
    pixel[1] = (color >>  8) & 0xFF;   /* G */
    pixel[2] = (color >> 16) & 0xFF;   /* R */
    if (bytes_per_pixel == 4) pixel[3] = 0x00;
}

void fb_put_pixel_alpha(uint32_t x, uint32_t y, uint32_t color, uint8_t alpha)
{
    if (alpha == 0) return;
    if (alpha == 255) {
        fb_put_pixel(x, y, color);
        return;
    }

    uint8_t *surface = fb_get_surface();
    uint32_t bytes_per_pixel = fb.bpp / 8;
    uint8_t *pixel = surface + y * fb.pitch + x * bytes_per_pixel;

    uint8_t b_dst = pixel[0];
    uint8_t g_dst = pixel[1];
    uint8_t r_dst = pixel[2];
    
    uint32_t sr = (color >> 16) & 0xFF;
    uint32_t sg = (color >> 8) & 0xFF;
    uint32_t sb = color & 0xFF;

    uint32_t r = (sr * alpha + r_dst * (255 - alpha)) / 255;
    uint32_t g = (sg * alpha + g_dst * (255 - alpha)) / 255;
    uint32_t b = (sb * alpha + b_dst * (255 - alpha)) / 255;

    pixel[0] = b & 0xFF;
    pixel[1] = g & 0xFF;
    pixel[2] = r & 0xFF;
}

void fb_fill_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color)
{
    /* Batch fill using memset-like operations for better performance */
    if (x >= fb.width || y >= fb.height) return;
    
    uint32_t end_x = (x + w > fb.width) ? fb.width : x + w;
    uint32_t end_y = (y + h > fb.height) ? fb.height : y + h;
    uint32_t bytes_per_pixel = fb.bpp / 8;
    uint8_t *surface = fb_get_surface();
    
    for (uint32_t row = y; row < end_y; row++) {
        uint8_t *pixel = surface + row * fb.pitch + x * bytes_per_pixel;
        for (uint32_t col = x; col < end_x; col++) {
            pixel[0] =  color        & 0xFF;
            pixel[1] = (color >>  8) & 0xFF;
            pixel[2] = (color >> 16) & 0xFF;
            if (bytes_per_pixel == 4) pixel[3] = 0x00;
            pixel += bytes_per_pixel;
        }
    }
}

void fb_draw_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color)
{
    fb_fill_rect(x,         y,         w, 1, color);
    fb_fill_rect(x,         y + h - 1, w, 1, color);
    fb_fill_rect(x,         y,         1, h, color);
    fb_fill_rect(x + w - 1, y,         1, h, color);
}

void fb_clear(uint32_t color)
{
    fb_fill_rect(0, 0, fb.width, fb.height, color);
}

void fb_blit_image(const uint32_t *pixels, uint32_t img_w, uint32_t img_h,
                   int32_t dst_x, int32_t dst_y, uint32_t transparent_key)
{
    uint8_t *surface = fb_get_surface();
    uint32_t bytes_per_pixel = fb.bpp / 8;
    
    for (uint32_t y = 0; y < img_h; y++) {
        for (uint32_t x = 0; x < img_w; x++) {
            uint32_t src = pixels[y * img_w + x];
            if ((src & 0x00FFFFFF) == (transparent_key & 0x00FFFFFF)) continue;

            int32_t px = dst_x + (int32_t)x;
            int32_t py = dst_y + (int32_t)y;

            if (px < 0 || py < 0) continue;
            if ((uint32_t)px >= fb.width || (uint32_t)py >= fb.height) continue;

            uint8_t *pixel = surface + py * fb.pitch + px * bytes_per_pixel;
            pixel[0] =  src        & 0xFF;
            pixel[1] = (src >>  8) & 0xFF;
            pixel[2] = (src >> 16) & 0xFF;
            if (bytes_per_pixel == 4) pixel[3] = 0x00;
        }
    }
}

void fb_draw_char(uint32_t x, uint32_t y, char c, uint32_t fg, uint32_t bg)
{
    if ((unsigned char)c < 32 || (unsigned char)c > 127) c = '?';
    const unsigned char *glyph = font8x8[(unsigned char)c - 32];
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            uint32_t color = (glyph[row] & (1 << col)) ? fg : bg;
            fb_put_pixel(x + col, y + row, color);
        }
    }
}

void fb_draw_string(uint32_t x, uint32_t y, const char *s, uint32_t fg, uint32_t bg)
{
    uint32_t cx = x;
    while (*s) {
        if (*s == '\n') {
            cx = x;
            y += 10;
        } else {
            fb_draw_char(cx, y, *s, fg, bg);
            cx += 9;
        }
        s++;
    }
}


/* Draw a string with integer pixel scaling (scale=1 same as normal) */
void fb_draw_string_scaled(uint32_t x, uint32_t y, const char *s,
                           uint32_t fg, uint32_t scale)
{
    if (scale < 1) scale = 1;
    uint32_t cx = x;
    while (*s) {
        if (*s == '\n') { cx = x; y += 8 * scale + 2; s++; continue; }
        char c = *s;
        if ((unsigned char)c < 32 || (unsigned char)c > 127) c = '?';
        const unsigned char *glyph = font8x8[(unsigned char)c - 32];
        for (uint32_t row = 0; row < 8; row++) {
            for (uint32_t col = 0; col < 8; col++) {
                if (glyph[row] & (1 << col)) {
                    fb_fill_rect(cx + col * scale, y + row * scale,
                                 scale, scale, fg);
                }
            }
        }
        cx += (8 * scale) + scale;   /* glyph width + 1 scaled pixel gap */
        s++;
    }
}

void fb_draw_logo_at(int32_t lx, int32_t ly)
{
    for (uint32_t row = 0; row < LOGO_HEIGHT; row++) {
        for (uint32_t col = 0; col < LOGO_WIDTH; col++) {
            uint32_t pixel = logo_pixels[row * LOGO_WIDTH + col];

            uint8_t r = (pixel >> 16) & 0xFF;
            uint8_t g = (pixel >>  8) & 0xFF;
            uint8_t b =  pixel        & 0xFF;
            if (r < 15 && g < 15 && b < 15) continue;

            int32_t x = lx + (int32_t)col;
            int32_t y = ly + (int32_t)row;
            if (x < 0 || y < 0) continue;
            if ((uint32_t)x >= fb.width || (uint32_t)y >= fb.height) continue;

            fb_put_pixel((uint32_t)x, (uint32_t)y, pixel);
        }
    }
}

void fb_draw_logo(void)
{
    int32_t lx = ((int32_t)fb.width  - (int32_t)LOGO_WIDTH)  / 2;
    int32_t ly = ((int32_t)fb.height - (int32_t)LOGO_HEIGHT) / 2 - 40;
    fb_draw_logo_at(lx, ly);
}


void fb_draw_boot_animation(void)
{
    if (!fb.addr || fb.width == 0 || fb.height == 0) return;

    const uint32_t frames = 40;
    const uint32_t bar_w = (fb.width * 3) / 5;
    const uint32_t bar_h = 20;
    const uint32_t bar_x = (fb.width - bar_w) / 2;
    const uint32_t bar_y = fb.height - 86;

    /* Draw static background and logo ONCE — not every frame */
    fb_fill_rect(0, 0, fb.width, fb.height, 0x060C22);

    int32_t lx = ((int32_t)fb.width  - (int32_t)LOGO_WIDTH)  / 2;
    int32_t ly = ((int32_t)fb.height - (int32_t)LOGO_HEIGHT) / 2 - 78;
    fb_draw_logo_at(lx, ly);

    fb_draw_string((fb.width - (10U * 9U)) / 2,
                   (uint32_t)(ly + (int32_t)LOGO_HEIGHT + 20),
                   "PENGUIN OS", COLOR_WHITE, 0x060C22);

    fb_draw_string((fb.width - (24U * 9U)) / 2,
                   (uint32_t)(ly + (int32_t)LOGO_HEIGHT + 36),
                   "Loading graphical desktop", COLOR_GRAY, 0x060C22);

    fb_fill_rect(bar_x, bar_y, bar_w, bar_h, 0x111B2A);
    fb_draw_rect(bar_x, bar_y, bar_w, bar_h, 0x2E4F68);

    /* Only redraw the progress bar fill each frame */
    for (uint32_t frame = 0; frame < frames; frame++) {
        if (bar_w > 4) {
            uint32_t inner_w = bar_w - 4;
            uint32_t progress = (inner_w * (frame + 1)) / frames;
            if (progress > 0)
                fb_fill_rect(bar_x + 2, bar_y + 2, progress, bar_h - 4, COLOR_ACCENT);
        }
        fb_delay(800000);
    }
}

void fb_draw_splash(void)
{
    fb_draw_boot_animation();
}