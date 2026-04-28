/**
 * Icon Manager for PenguinOS
 * Handles dynamic icon loading, scaling, and caching
 * 
 * Features:
 * - Automatic scaling based on target dimensions
 * - LRU cache to prevent redundant operations
 * - Memory-efficient on-demand loading
 * - Support for different resolutions
 */

#ifndef ICON_MANAGER_H
#define ICON_MANAGER_H

#include <stdint.h>
#include "fat16.h"
#include "resource_types.h"
#include "resource_manager.h"

/* Icon identifiers */
typedef enum {
    ICON_LOGO_PENGUIN = 0,
    ICON_CALC = 1,
    ICON_EDITOR = 2,
    ICON_SNAKE = 3,
    ICON_EXPLORER = 4,
    ICON_TERMINAL = 5,
    ICON_COUNT = 6
} icon_id_t;

/* Icon metadata */
typedef struct {
    icon_id_t id;
    const char *filename;
    const char *label;
    uint32_t default_width;
    uint32_t default_height;
    uint8_t priority;           // Loading priority (0=low, 255=high)
} icon_meta_t;

/* Scaled icon cache entry */
typedef struct icon_cache_entry {
    icon_id_t icon_id;
    uint32_t scaled_width;
    uint32_t scaled_height;
    image_t *scaled_image;
    uint32_t last_accessed;     // Timestamp for LRU
    uint8_t ref_count;          // Reference counter
    struct icon_cache_entry *next;
} icon_cache_entry_t;

/* Icon manager state */
typedef struct {
    fat16_fs_t *fs;
    icon_cache_entry_t *cache_head;
    uint32_t cache_size;        // Current cache size in bytes
    uint32_t cache_max;         // Maximum cache size (default: 10MB)
    uint32_t access_counter;    // For LRU tracking
    uint8_t initialized;
} icon_manager_t;

/* Initialize icon manager */
int icon_manager_init(fat16_fs_t *fs);

/* Get scaled icon (loads and caches if needed) */
image_t* icon_manager_get_icon(icon_id_t icon_id, uint32_t width, uint32_t height);

/* Release icon reference */
void icon_manager_release_icon(icon_id_t icon_id, uint32_t width, uint32_t height);

/* Get icon metadata */
icon_meta_t icon_manager_get_meta(icon_id_t icon_id);

/* Clear cache */
void icon_manager_clear_cache(void);

/* Set cache limit */
void icon_manager_set_cache_limit(uint32_t max_bytes);

/* Get cache statistics */
typedef struct {
    uint32_t total_entries;
    uint32_t total_size;
    uint32_t max_size;
    uint32_t hits;
    uint32_t misses;
} icon_cache_stats_t;

icon_cache_stats_t icon_manager_get_stats(void);

/* Cleanup and free resources */
void icon_manager_cleanup(void);

#endif /* ICON_MANAGER_H */
