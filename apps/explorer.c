#include <stdint.h>
#include <stddef.h>
#include "explorer.h"
#include "fb.h"
#include "fat16.h"
#include "string.h"

extern fat16_fs_t g_fs;

#define EXPLORER_MAX_ENTRIES 32
#define EXPLORER_PAD_X 20
#define EXPLORER_PAD_Y 60
#define EXPLORER_ITEM_H 20
#define EXPLORER_COLS 1

typedef struct {
    fat16_dir_entry_t entries[EXPLORER_MAX_ENTRIES];
    int entry_count;
    int selected_index;
    uint32_t current_cluster;
} explorer_state_t;

static explorer_state_t explorer = {0};

static void explorer_refresh_directory(void)
{
    explorer.entry_count = fat16_list_dir_at_cluster(&g_fs, explorer.current_cluster,
                                                      explorer.entries, EXPLORER_MAX_ENTRIES);
    if (explorer.selected_index >= explorer.entry_count && explorer.entry_count > 0) {
        explorer.selected_index = explorer.entry_count - 1;
    }
}

static void explorer_draw(void)
{
    fb_clear(0x0A0F1E);

    /* Title bar */
    fb_fill_rect(0, 0, fb.width, 50, 0x1A1A2E);
    fb_draw_string(EXPLORER_PAD_X, 10, "File Explorer [Q quit]", COLOR_ACCENT, 0x1A1A2E);
    fb_draw_string(EXPLORER_PAD_X, 30, "Use arrows to navigate, Enter to open, Del to delete",
                   COLOR_WHITE, 0x1A1A2E);

    /* Directory listing */
    for (int i = 0; i < explorer.entry_count && i < 20; i++) {
        uint32_t y = EXPLORER_PAD_Y + i * EXPLORER_ITEM_H;
        uint32_t color = (i == explorer.selected_index) ? 0xFFFFFF : 0xCCCCCC;
        uint32_t bg = (i == explorer.selected_index) ? 0x333366 : 0x0A0F1E;

        /* Draw selection background */
        if (i == explorer.selected_index) {
            fb_fill_rect(EXPLORER_PAD_X, y - 2, fb.width - 2 * EXPLORER_PAD_X, EXPLORER_ITEM_H, bg);
        }

        /* Draw entry indicator (folder vs file) */
        char indicator = (explorer.entries[i].attributes & 0x10) ? '[' : ' ';
        fb_draw_char(EXPLORER_PAD_X, y, indicator, color, bg);

        /* Draw filename */
        uint8_t *name = explorer.entries[i].filename;
        for (int j = 0; j < 8 && name[j] != ' '; j++) {
            char c = (char)name[j];
            fb_draw_char(EXPLORER_PAD_X + 8 + j * 8, y, c, color, bg);
        }

        /* Draw extension if present */
        uint8_t *ext = explorer.entries[i].extension;
        int has_ext = 0;
        for (int j = 0; j < 3 && ext[j] != ' '; j++) {
            if (!has_ext) {
                fb_draw_char(EXPLORER_PAD_X + 88, y, '.', color, bg);
                has_ext = 1;
            }
            char c = (char)ext[j];
            fb_draw_char(EXPLORER_PAD_X + 96 + j * 8, y, c, color, bg);
        }

        /* Draw file size for files */
        if (!(explorer.entries[i].attributes & 0x10)) {
            (void)explorer.entries[i].file_size;  /* Reserved for future use */
        }
    }

    /* Status bar */
    fb_fill_rect(0, fb.height - 30, fb.width, 30, 0x1A1A2E);
    fb_draw_string(EXPLORER_PAD_X, fb.height - 20, "Entries: ", COLOR_WHITE, 0x1A1A2E);
    fb_draw_char(EXPLORER_PAD_X + 72, fb.height - 20, (char)('0' + (explorer.entry_count % 10)),
                 COLOR_WHITE, 0x1A1A2E);
}

void explorer_run(void)
{
    explorer.current_cluster = g_fs.current_dir_cluster;
    explorer.selected_index = 0;
    explorer_refresh_directory();
    explorer_draw();
}

void explorer_handle_key(char key)
{
    if (key == 'q' || key == 'Q') {
        return;  /* Return to desktop handled by keyboard.c */
    }

    switch (key) {
        case 'w':
        case 'W':
            /* Up arrow or W key */
            if (explorer.selected_index > 0) {
                explorer.selected_index--;
                explorer_draw();
            }
            break;

        case 's':
        case 'S':
            /* Down arrow or S key */
            if (explorer.selected_index < explorer.entry_count - 1) {
                explorer.selected_index++;
                explorer_draw();
            }
            break;

        case '\n':
        case '\r':
            /* Enter - open file or directory */
            if (explorer.selected_index >= 0 && explorer.selected_index < explorer.entry_count) {
                fat16_dir_entry_t *entry = &explorer.entries[explorer.selected_index];

                if (entry->attributes & 0x10) {  /* Directory */
                    /* Navigate into directory */
                    if (fat16_change_dir_by_entry(&g_fs, entry) == 0) {
                        explorer.current_cluster = g_fs.current_dir_cluster;
                        explorer.selected_index = 0;
                        explorer_refresh_directory();
                        explorer_draw();
                    }
                } else {  /* File */
                    /* Could open in text editor here */
                    fb_draw_string(EXPLORER_PAD_X, fb.height - 40, "Opening file...",
                                   COLOR_YELLOW, 0x0A0F1E);
                }
            }
            break;

        case '\b':
            /* Backspace - go back to parent directory */
            if (explorer.current_cluster != 0) {
                fat16_change_dir(&g_fs, "..");
                explorer.current_cluster = g_fs.current_dir_cluster;
                explorer.selected_index = 0;
                explorer_refresh_directory();
                explorer_draw();
            }
            break;
    }
}

void explorer_tick(void)
{
    /* Could add animations here */
}
