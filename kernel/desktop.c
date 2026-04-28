/**
 * Desktop Implementation
 * Modern professional desktop UI for PenguinOS
 */

#include "desktop.h"
#include "icon_manager.h"
#include "fb.h"
#include <string.h>

static desktop_t g_desktop = {0};

/* Icon label strings */
static const char* g_icon_labels[] = {
    "PenguinOS",
    "Calculator",
    "Text Editor",
    "Snake Game",
    "File Explorer",
    "Terminal"
};

/* Draw text with shadow effect (for better readability) */
static void desktop_draw_text_shadow(uint32_t x, uint32_t y, const char *text, 
                                     uint32_t fg_color, uint32_t bg_color) {
    /* Shadow offset */
    fb_draw_string(x + 1, y + 1, text, DESKTOP_TEXT_SHADOW, bg_color);
    /* Main text */
    fb_draw_string(x, y, text, fg_color, bg_color);
}

/* Calculate icon position in grid */
static void desktop_calc_icon_pos(uint32_t index, uint32_t *x, uint32_t *y) {
    uint32_t col = index % DESKTOP_GRID_COLS;
    uint32_t row = index / DESKTOP_GRID_COLS;
    
    /* Center the grid horizontally */
    uint32_t grid_width = DESKTOP_GRID_COLS * DESKTOP_ICON_SIZE + 
                         (DESKTOP_GRID_COLS - 1) * DESKTOP_ICON_SPACING;
    uint32_t start_x = (fb.width - grid_width) / 2;
    uint32_t start_y = DESKTOP_TASKBAR_HEIGHT + 50;
    
    *x = start_x + col * (DESKTOP_ICON_SIZE + DESKTOP_ICON_SPACING);
    *y = start_y + row * (DESKTOP_ICON_SIZE + DESKTOP_ICON_LABEL_HEIGHT + DESKTOP_ICON_SPACING);
}

/* Initialize desktop */
int desktop_init(fat16_fs_t *fs) {
    if (!fs) return -1;
    
    /* Initialize icon manager */
    if (icon_manager_init(fs) != 0) {
        return -1;
    }
    
    /* Setup desktop icons */
    g_desktop.icon_count = 6;
    g_desktop.selected_icon = 0;
    g_desktop.visible = 1;
    g_desktop.dirty = 1;
    
    for (uint32_t i = 0; i < g_desktop.icon_count; i++) {
        g_desktop.icons[i].icon_id = (icon_id_t)i;
        g_desktop.icons[i].label = g_icon_labels[i];
        desktop_calc_icon_pos(i, &g_desktop.icons[i].x, &g_desktop.icons[i].y);
        g_desktop.icons[i].width = DESKTOP_ICON_SIZE;
        g_desktop.icons[i].height = DESKTOP_ICON_SIZE + DESKTOP_ICON_LABEL_HEIGHT;
        g_desktop.icons[i].highlighted = (i == 0) ? 1 : 0;
    }
    
    return 0;
}

/* Draw background with gradient */
void desktop_draw_background(void) {
    /* Fallback: solid dark blue with subtle gradient */
    fb_clear(DESKTOP_BG_COLOR);
    
    /* Subtle gradient overlay */
    for (uint32_t y = 0; y < fb.height / 4; y++) {
        uint32_t brightness = (y * 10) / (fb.height / 4);
        uint32_t color = DESKTOP_BG_COLOR + (brightness << 16);
        fb_fill_rect(0, y, fb.width, 1, color);
    }
}

/* Draw taskbar at top */
void desktop_draw_taskbar(void) {
    /* Taskbar background */
    fb_fill_rect(0, 0, fb.width, DESKTOP_TASKBAR_HEIGHT, DESKTOP_TASKBAR_COLOR);
    
    /* Separator line */
    fb_fill_rect(0, DESKTOP_TASKBAR_HEIGHT - 2, fb.width, 2, 0x2A3A5E);
    
    /* Title text */
    desktop_draw_text_shadow(64, 12, "PenguinOS - Modern Desktop", 
                            DESKTOP_TEXT_COLOR, DESKTOP_TASKBAR_COLOR);
    
    /* Time/status area (right) - placeholder */
    desktop_draw_text_shadow(fb.width - 200, 12, "Ready", 
                            DESKTOP_TEXT_COLOR, DESKTOP_TASKBAR_COLOR);
}

/* Draw single icon with label */
static void desktop_draw_icon(desktop_icon_t *icon) {
    /* Load and display icon */
    image_t *img = icon_manager_get_icon(icon->icon_id, DESKTOP_ICON_SIZE, DESKTOP_ICON_SIZE);
    
    if (img && img->pixels) {
        /* Draw icon background (highlight if selected) */
        if (icon->highlighted) {
            fb_fill_rect(icon->x - 5, icon->y - 5, 
                        icon->width + 10, DESKTOP_ICON_SIZE + 10, 
                        DESKTOP_HIGHLIGHT_COLOR);
        }
        
        /* Draw icon using fb_blit_image */
        fb_blit_image(img->pixels, img->width, img->height, 
                     (int32_t)icon->x, (int32_t)icon->y, 0);
    }
    
    /* Draw label below icon */
    uint32_t label_y = icon->y + DESKTOP_ICON_SIZE + 5;
    desktop_draw_text_shadow(icon->x, label_y, icon->label, 
                            DESKTOP_TEXT_COLOR, DESKTOP_BG_COLOR);
}

/* Draw icon grid */
void desktop_draw_icons(void) {
    for (uint32_t i = 0; i < g_desktop.icon_count; i++) {
        desktop_draw_icon(&g_desktop.icons[i]);
    }
}

/* Main desktop draw function */
void desktop_draw(void) {
    if (!g_desktop.visible) return;
    
    desktop_draw_background();
    desktop_draw_taskbar();
    desktop_draw_icons();
    
    g_desktop.dirty = 0;
}

/* Update desktop state */
void desktop_update(void) {
    /* Update animations, input handling, etc. */
    /* This would be called in kernel loop */
}

/* Handle mouse click on desktop */
int desktop_handle_click(uint32_t x, uint32_t y) {
    for (uint32_t i = 0; i < g_desktop.icon_count; i++) {
        desktop_icon_t *icon = &g_desktop.icons[i];
        if (x >= icon->x && x < icon->x + icon->width &&
            y >= icon->y && y < icon->y + icon->height) {
            
            /* Update selection */
            if (g_desktop.selected_icon != i) {
                g_desktop.icons[g_desktop.selected_icon].highlighted = 0;
                g_desktop.selected_icon = i;
                icon->highlighted = 1;
                g_desktop.dirty = 1;
            }
            return i;  /* Return icon ID */
        }
    }
    return -1;  /* No icon clicked */
}

/* Handle keyboard input */
int desktop_handle_key(uint32_t key) {
    switch (key) {
        case 0x4D:  /* Right arrow */
            if (g_desktop.selected_icon + 1 < g_desktop.icon_count) {
                g_desktop.icons[g_desktop.selected_icon].highlighted = 0;
                g_desktop.selected_icon++;
                g_desktop.icons[g_desktop.selected_icon].highlighted = 1;
                g_desktop.dirty = 1;
            }
            break;
        
        case 0x4B:  /* Left arrow */
            if (g_desktop.selected_icon > 0) {
                g_desktop.icons[g_desktop.selected_icon].highlighted = 0;
                g_desktop.selected_icon--;
                g_desktop.icons[g_desktop.selected_icon].highlighted = 1;
                g_desktop.dirty = 1;
            }
            break;
        
        case 0x50:  /* Down arrow */
            if (g_desktop.selected_icon + DESKTOP_GRID_COLS < g_desktop.icon_count) {
                g_desktop.icons[g_desktop.selected_icon].highlighted = 0;
                g_desktop.selected_icon += DESKTOP_GRID_COLS;
                g_desktop.icons[g_desktop.selected_icon].highlighted = 1;
                g_desktop.dirty = 1;
            }
            break;
        
        case 0x48:  /* Up arrow */
            if (g_desktop.selected_icon >= DESKTOP_GRID_COLS) {
                g_desktop.icons[g_desktop.selected_icon].highlighted = 0;
                g_desktop.selected_icon -= DESKTOP_GRID_COLS;
                g_desktop.icons[g_desktop.selected_icon].highlighted = 1;
                g_desktop.dirty = 1;
            }
            break;
        
        case 0x1C:  /* Enter */
            return g_desktop.selected_icon;  /* Activate icon */
    }
    
    return -1;
}

/* Show/hide desktop */
void desktop_set_visible(uint8_t visible) {
    g_desktop.visible = visible;
    g_desktop.dirty = 1;
}

/* Get selected icon */
icon_id_t desktop_get_selected_icon(void) {
    return g_desktop.icons[g_desktop.selected_icon].icon_id;
}

/* Cleanup */
void desktop_cleanup(void) {
    icon_manager_cleanup();
}
