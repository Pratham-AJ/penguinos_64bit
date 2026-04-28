/**
 * Boot Animation Implementation
 */

#include "boot_animation.h"
#include "icon_manager.h"
#include "fb.h"
#include <string.h>

#define BOOT_ANIM_PROGRESS_WIDTH 300
#define BOOT_ANIM_PROGRESS_HEIGHT 20

static uint32_t g_boot_progress = 0;
static uint32_t g_boot_progress_total = 100;

/* Draw centered text */
static void boot_draw_text_centered(uint32_t y, const char *text, uint32_t color) {
    uint32_t text_width = 0;
    for (const char *p = text; *p; p++) {
        text_width += 8;  /* Approximate character width */
    }
    uint32_t x = (fb.width - text_width) / 2;
    fb_draw_string(x, y, text, color, 0x0F2948);
}

/* Draw progress bar */
static void boot_draw_progress_bar(uint32_t current, uint32_t total) {
    if (total == 0) total = 1;
    
    uint32_t bar_x = (fb.width - BOOT_ANIM_PROGRESS_WIDTH) / 2;
    uint32_t bar_y = fb.height / 2 + 150;
    
    /* Background */
    fb_fill_rect(bar_x - 2, bar_y - 2, 
                BOOT_ANIM_PROGRESS_WIDTH + 4, BOOT_ANIM_PROGRESS_HEIGHT + 4,
                0x2A3A5E);
    
    /* Border */
    fb_fill_rect(bar_x, bar_y, 
                BOOT_ANIM_PROGRESS_WIDTH, BOOT_ANIM_PROGRESS_HEIGHT,
                0x0F2948);
    
    /* Progress fill */
    uint32_t fill_width = (current * BOOT_ANIM_PROGRESS_WIDTH) / total;
    if (fill_width > 0) {
        fb_fill_rect(bar_x, bar_y, fill_width, BOOT_ANIM_PROGRESS_HEIGHT, 0x4A7FFF);
    }
    
    /* Percentage text */
    static char progress_text[16];
    uint32_t percent = (current * 100) / total;
    
    /* Simple integer to string conversion */
    int i = 0;
    if (percent >= 100) {
        progress_text[i++] = '1';
        progress_text[i++] = '0';
        progress_text[i++] = '0';
    } else if (percent >= 10) {
        progress_text[i++] = '0' + (percent / 10);
        progress_text[i++] = '0' + (percent % 10);
    } else {
        progress_text[i++] = '0';
        progress_text[i++] = '0' + percent;
    }
    progress_text[i++] = '%';
    progress_text[i] = 0;
    
    boot_draw_text_centered(bar_y + BOOT_ANIM_PROGRESS_HEIGHT + 10, progress_text, 0xFFFFFF);
}

/* Initialize boot animation */
void boot_animation_init(void) {
    g_boot_progress = 0;
    g_boot_progress_total = 100;
}

/* Draw splash screen */
void boot_animation_splash(void) {
    /* Fallback: solid dark blue */
    fb_clear(0x0F2948);
    
    /* Draw penguin logo in center */
    image_t *logo = icon_manager_get_icon(ICON_LOGO_PENGUIN, 200, 200);
    if (logo && logo->pixels) {
        uint32_t logo_x = (fb.width - 200) / 2;
        uint32_t logo_y = (fb.height - 200) / 2 - 100;
        
        fb_blit_image(logo->pixels, logo->width, logo->height,
                     (int32_t)logo_x, (int32_t)logo_y, 0);
    }
    
    /* Draw title */
    boot_draw_text_centered(fb.height / 2 + 150, "PenguinOS", 0xFFFFFF);
}

/* Draw boot screen with progress */
void boot_animation_draw(boot_stage_t stage, uint32_t progress) {
    fb_clear(0x0F2948);
    
    /* Draw penguin logo */
    image_t *logo = icon_manager_get_icon(ICON_LOGO_PENGUIN, 150, 150);
    if (logo && logo->pixels) {
        uint32_t logo_x = (fb.width - 150) / 2;
        uint32_t logo_y = fb.height / 2 - 150;
        
        fb_blit_image(logo->pixels, logo->width, logo->height,
                     (int32_t)logo_x, (int32_t)logo_y, 0);
    }
    
    /* Draw stage text */
    const char *stage_text = "Initializing...";
    switch (stage) {
        case BOOT_STAGE_SPLASH:
            stage_text = "Starting PenguinOS...";
            break;
        case BOOT_STAGE_LOGO:
            stage_text = "Loading kernel...";
            break;
        case BOOT_STAGE_INIT:
            stage_text = "Initializing systems...";
            break;
        case BOOT_STAGE_READY:
            stage_text = "Ready!";
            break;
    }
    
    boot_draw_text_centered(fb.height / 2 + 50, stage_text, 0xFFFFFF);
    
    /* Draw progress bar */
    boot_draw_progress_bar(progress, 100);
}

/* Transition to desktop (fade effect) */
void boot_animation_transition_to_desktop(void) {
    /* Simple fade by drawing semi-transparent black overlays */
    for (int alpha = 255; alpha >= 0; alpha -= 51) {
        /* This is a simple version - real implementation would use 
           blending. For now, just clear in steps. */
        if (alpha > 128) {
            fb_fill_rect(0, 0, fb.width, fb.height, 0x0F2948);
        } else if (alpha > 64) {
            fb_fill_rect(0, 0, fb.width, fb.height, 0x000000);
        }
    }
}
