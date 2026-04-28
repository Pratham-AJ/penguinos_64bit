/**
 * Modern Desktop UI for PenguinOS
 * Implements professional desktop layout with icon grid, taskbar, and modern styling
 */

#ifndef DESKTOP_H
#define DESKTOP_H

#include <stdint.h>
#include "fb.h"
#include "icon_manager.h"
#include "fat16.h"

/* Desktop layout constants */
#define DESKTOP_TASKBAR_HEIGHT 64
#define DESKTOP_ICON_SIZE 128
#define DESKTOP_ICON_LABEL_HEIGHT 30
#define DESKTOP_ICON_SPACING 20
#define DESKTOP_GRID_COLS 2
#define DESKTOP_GRID_ROWS 3

/* Desktop colors */
#define DESKTOP_BG_COLOR 0x0B1929
#define DESKTOP_TASKBAR_COLOR 0x1A1A2E
#define DESKTOP_TEXT_COLOR 0xFFFFFF
#define DESKTOP_TEXT_SHADOW 0x000000
#define DESKTOP_HIGHLIGHT_COLOR 0x4A7FFF

/* Desktop icon item */
typedef struct {
    icon_id_t icon_id;
    const char *label;
    uint32_t x;
    uint32_t y;
    uint32_t width;
    uint32_t height;
    uint8_t highlighted;
} desktop_icon_t;

/* Desktop state */
typedef struct {
    desktop_icon_t icons[DESKTOP_GRID_ROWS * DESKTOP_GRID_COLS];
    uint32_t icon_count;
    uint32_t selected_icon;
    uint8_t visible;
    uint8_t dirty;  /* Redraw needed */
} desktop_t;

/* Initialize desktop */
int desktop_init(fat16_fs_t *fs);

/* Draw desktop (background + taskbar + icons) */
void desktop_draw(void);

/* Draw background */
void desktop_draw_background(void);

/* Draw taskbar at top */
void desktop_draw_taskbar(void);

/* Draw icon grid */
void desktop_draw_icons(void);

/* Update desktop (input handling, state changes) */
void desktop_update(void);

/* Show/hide desktop */
void desktop_set_visible(uint8_t visible);

/* Handle mouse click on desktop */
int desktop_handle_click(uint32_t x, uint32_t y);

/* Handle keyboard input */
int desktop_handle_key(uint32_t key);

/* Get selected icon */
icon_id_t desktop_get_selected_icon(void);

/* Cleanup */
void desktop_cleanup(void);

#endif /* DESKTOP_H */
