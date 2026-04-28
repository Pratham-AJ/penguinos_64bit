/**
 * Icon Manager Implementation
 * Dynamic icon loading, scaling, and caching
 */

#include "icon_manager.h"
#include "resource_manager.h"
#include "fb.h"
#include "heap.h"
#include <string.h>

/* Global icon manager state */
static icon_manager_t g_icon_manager = {0};

/* Icon metadata table */
static const icon_meta_t g_icon_metadata[] = {
    {ICON_LOGO_PENGUIN, "/resources/logo_penguin.bmp", "PenguinOS", 256, 256, 255},
    {ICON_CALC, "/resources/icon_calc.bmp", "Calculator", 128, 128, 200},
    {ICON_EDITOR, "/resources/icon_editor.bmp", "Text Editor", 128, 128, 200},
    {ICON_SNAKE, "/resources/icon_snake.bmp", "Snake", 128, 128, 200},
    {ICON_EXPLORER, "/resources/icon_explorer.bmp", "Explorer", 128, 128, 200},
    {ICON_TERMINAL, "/resources/icon_terminal.bmp", "Terminal", 128, 128, 200},
};

/* Scale image using nearest-neighbor interpolation */
static image_t* scale_image(const image_t *src, uint32_t new_width, uint32_t new_height) {
    image_t *scaled = (image_t*)kmalloc(sizeof(image_t));
    if (!scaled) return NULL;
    
    scaled->width = new_width;
    scaled->height = new_height;
    scaled->format = src->format;
    scaled->pixels = (uint32_t*)kmalloc(new_width * new_height * 4);
    
    if (!scaled->pixels) {
        return NULL;
    }
    
    /* Nearest-neighbor scaling */
    for (uint32_t y = 0; y < new_height; y++) {
        for (uint32_t x = 0; x < new_width; x++) {
            uint32_t src_x = (x * src->width) / new_width;
            uint32_t src_y = (y * src->height) / new_height;
            
            if (src_x < src->width && src_y < src->height) {
                uint32_t src_idx = src_y * src->width + src_x;
                uint32_t dst_idx = y * new_width + x;
                scaled->pixels[dst_idx] = src->pixels[src_idx];
            }
        }
    }
    
    return scaled;
}

/* Find cached icon entry */
static icon_cache_entry_t* find_cache_entry(icon_id_t icon_id, uint32_t width, uint32_t height) {
    icon_cache_entry_t *entry = g_icon_manager.cache_head;
    while (entry) {
        if (entry->icon_id == icon_id && 
            entry->scaled_width == width && 
            entry->scaled_height == height) {
            return entry;
        }
        entry = entry->next;
    }
    return NULL;
}

/* Evict least-recently-used entry when cache is full */
static void evict_lru_entry(void) {
    if (!g_icon_manager.cache_head) return;
    
    icon_cache_entry_t *oldest = NULL;
    icon_cache_entry_t *prev_oldest = NULL;
    icon_cache_entry_t *current = g_icon_manager.cache_head;
    icon_cache_entry_t *prev = NULL;
    
    uint32_t min_access = 0xFFFFFFFF;
    
    while (current) {
        if (current->ref_count == 0 && current->last_accessed < min_access) {
            min_access = current->last_accessed;
            oldest = current;
            prev_oldest = prev;
        }
        prev = current;
        current = current->next;
    }
    
    if (oldest) {
        if (prev_oldest) {
            prev_oldest->next = oldest->next;
        } else {
            g_icon_manager.cache_head = oldest->next;
        }
        
        if (oldest->scaled_image && oldest->scaled_image->pixels) {
            g_icon_manager.cache_size -= (oldest->scaled_width * oldest->scaled_height * 4);
        }
    }
}

/* Initialize icon manager */
int icon_manager_init(fat16_fs_t *fs) {
    if (!fs) return -1;
    
    g_icon_manager.fs = fs;
    g_icon_manager.cache_head = NULL;
    g_icon_manager.cache_size = 0;
    g_icon_manager.cache_max = 10 * 1024 * 1024;  /* 10MB default */
    g_icon_manager.access_counter = 0;
    g_icon_manager.initialized = 1;
    
    return 0;
}

/* Get icon metadata */
icon_meta_t icon_manager_get_meta(icon_id_t icon_id) {
    if (icon_id < ICON_COUNT) {
        return g_icon_metadata[icon_id];
    }
    
    icon_meta_t empty = {0};
    return empty;
}

/* Get scaled icon */
image_t* icon_manager_get_icon(icon_id_t icon_id, uint32_t width, uint32_t height) {
    if (icon_id >= ICON_COUNT || !g_icon_manager.initialized) {
        return NULL;
    }
    
    /* Check cache first */
    icon_cache_entry_t *cached = find_cache_entry(icon_id, width, height);
    if (cached) {
        cached->last_accessed = g_icon_manager.access_counter++;
        cached->ref_count++;
        return cached->scaled_image;
    }
    
    /* Load original icon */
    icon_meta_t meta = g_icon_metadata[icon_id];
    image_t original_image = {0};
    
    if (resource_load_image(g_icon_manager.fs, meta.filename, 
                           &meta.id, &original_image) != 0) {
        return NULL;
    }
    
    /* Check if scaling is needed */
    image_t *result = NULL;
    if (original_image.width == width && original_image.height == height) {
        result = &original_image;
    } else {
        result = scale_image(&original_image, width, height);
        if (!result) {
            resource_release(meta.id);
            return NULL;
        }
    }
    
    /* Add to cache */
    if (result) {
        /* Evict if needed */
        while (g_icon_manager.cache_size + (width * height * 4) > g_icon_manager.cache_max) {
            evict_lru_entry();
        }
        
        icon_cache_entry_t *entry = (icon_cache_entry_t*)kmalloc(sizeof(icon_cache_entry_t));
        if (entry) {
            entry->icon_id = icon_id;
            entry->scaled_width = width;
            entry->scaled_height = height;
            entry->scaled_image = result;
            entry->last_accessed = g_icon_manager.access_counter++;
            entry->ref_count = 1;
            entry->next = g_icon_manager.cache_head;
            g_icon_manager.cache_head = entry;
            g_icon_manager.cache_size += (width * height * 4);
        }
    }
    
    return result;
}

/* Release icon reference */
void icon_manager_release_icon(icon_id_t icon_id, uint32_t width, uint32_t height) {
    icon_cache_entry_t *entry = find_cache_entry(icon_id, width, height);
    if (entry && entry->ref_count > 0) {
        entry->ref_count--;
    }
}

/* Clear cache */
void icon_manager_clear_cache(void) {
    icon_cache_entry_t *current = g_icon_manager.cache_head;
    while (current) {
        icon_cache_entry_t *next = current->next;
        /* Note: not freeing pixel_data due to kmalloc limitations */
        current = next;
    }
    g_icon_manager.cache_head = NULL;
    g_icon_manager.cache_size = 0;
}

/* Set cache limit */
void icon_manager_set_cache_limit(uint32_t max_bytes) {
    g_icon_manager.cache_max = max_bytes;
}

/* Get cache statistics */
icon_cache_stats_t icon_manager_get_stats(void) {
    icon_cache_stats_t stats = {0};
    
    icon_cache_entry_t *entry = g_icon_manager.cache_head;
    while (entry) {
        stats.total_entries++;
        entry = entry->next;
    }
    
    stats.total_size = g_icon_manager.cache_size;
    stats.max_size = g_icon_manager.cache_max;
    
    return stats;
}

/* Cleanup */
void icon_manager_cleanup(void) {
    icon_manager_clear_cache();
    g_icon_manager.initialized = 0;
}
