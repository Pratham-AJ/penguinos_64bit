/* Asset manifest - defines available resources */
#ifndef ASSET_MANIFEST_H
#define ASSET_MANIFEST_H

#include <stdint.h>

/* Asset IDs */
#define ASSET_LOGO_PENGUIN    1
#define ASSET_ICON_CALC       2
#define ASSET_ICON_EDITOR     3
#define ASSET_ICON_SNAKE      4
#define ASSET_ICON_EXPLORER   5
#define ASSET_BG_DESKTOP      6
#define ASSET_BOOT_SPLASH     7

/* Asset metadata structure */
typedef struct {
    uint32_t id;
    char path[64];
    char description[64];
    uint16_t width;
    uint16_t height;
    uint8_t priority;  /* 0=preload, 1=on-demand */
} asset_info_t;

/* Asset registry */
static const asset_info_t asset_registry[] = {
    {
        ASSET_LOGO_PENGUIN,
        "/resources/logo_penguin.bmp",
        "Main PenguinOS Logo",
        200, 100,
        0  /* Preload */
    },
    {
        ASSET_ICON_CALC,
        "/resources/icon_calc.bmp",
        "Calculator App Icon",
        64, 64,
        0
    },
    {
        ASSET_ICON_EDITOR,
        "/resources/icon_editor.bmp",
        "Text Editor Icon",
        64, 64,
        0
    },
    {
        ASSET_ICON_SNAKE,
        "/resources/icon_snake.bmp",
        "Snake Game Icon",
        64, 64,
        0
    },
    {
        ASSET_ICON_EXPLORER,
        "/resources/icon_explorer.bmp",
        "File Explorer Icon",
        64, 64,
        0
    },
    {
        ASSET_BG_DESKTOP,
        "/resources/bg_desktop.bmp",
        "Desktop Background",
        1920, 1080,
        1  /* On-demand */
    },
    {
        ASSET_BOOT_SPLASH,
        "/resources/splash_boot.bmp",
        "Boot Splash Screen",
        1920, 1080,
        0  /* Preload */
    }
};

#define NUM_ASSETS (sizeof(asset_registry) / sizeof(asset_registry[0]))

#endif
