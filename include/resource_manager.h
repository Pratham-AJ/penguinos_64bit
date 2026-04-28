#ifndef RESOURCE_MANAGER_H
#define RESOURCE_MANAGER_H

#include <stdint.h>
#include "resource_types.h"
#include "fat16.h"

/*
 * Initialize the resource manager
 * max_cache_size: Maximum bytes to keep in memory (e.g., 2MB = 2097152)
 */
void resource_manager_init(uint32_t max_cache_size);

/*
 * Load an image resource from the filesystem
 * Returns 0 on success, -1 on failure
 * Resource is cached in memory after loading
 */
int resource_load_image(fat16_fs_t *fs, const char *filename, 
                        uint32_t *out_id, image_t *out_image);

/*
 * Get a cached resource by ID
 * Returns pointer to image data, NULL if not found
 */
image_t* resource_get_image(uint32_t resource_id);

/*
 * Release a resource (decrements ref count)
 * When ref_count reaches 0, can be evicted from cache
 */
void resource_release(uint32_t resource_id);

/*
 * Clear all cached resources and free memory
 */
void resource_manager_cleanup(void);

/*
 * Print cache statistics to screen
 */
void resource_manager_stats(void);

/*
 * Pre-load critical resources (logo, app icons)
 */
int resource_preload_ui_assets(fat16_fs_t *fs);

/*
 * Evict least-recently-used resources if cache exceeds limit
 */
void resource_manager_evict_lru(void);

#endif
