#include <stdint.h>
#include <string.h>
#include "resource_manager.h"
#include "resource_types.h"
#include "fat16.h"
#include "screen.h"
#include "heap.h"

static resource_manager_t resource_mgr = {0};

/* Simple string functions for freestanding environment */
static int simple_strcmp(const char *s1, const char *s2)
{
    while (*s1 && *s2) {
        if (*s1 != *s2) return (*s1 < *s2) ? -1 : 1;
        s1++;
        s2++;
    }
    if (*s1 != *s2) return (*s1 < *s2) ? -1 : 1;
    return 0;
}

static char* simple_strncpy(char *dst, const char *src, int n)
{
    for (int i = 0; i < n && src[i]; i++) {
        dst[i] = src[i];
    }
    if (n > 0) dst[n-1] = '\0';
    return dst;
}

void resource_manager_init(uint32_t max_cache_size)
{
    resource_mgr.cache = NULL;
    resource_mgr.cache_size = 0;
    resource_mgr.cache_max = max_cache_size;
    resource_mgr.resource_count = 0;
}

static int parse_png_header(const uint8_t *data, uint32_t size,
                            uint32_t *width, uint32_t *height)
{
    if (size < 24) return -1;
    
    if (data[0] != 0x89 || data[1] != 'P' || 
        data[2] != 'N' || data[3] != 'G') {
        return -1;
    }
    
    if (data[8] != 'I' || data[9] != 'H' || 
        data[10] != 'D' || data[11] != 'R') {
        return -1;
    }
    
    *width = ((uint32_t)data[16] << 24) | ((uint32_t)data[17] << 16) |
             ((uint32_t)data[18] << 8) | data[19];
    *height = ((uint32_t)data[20] << 24) | ((uint32_t)data[21] << 16) |
              ((uint32_t)data[22] << 8) | data[23];
    
    return 0;
}

static int parse_jpeg_header(const uint8_t *data, uint32_t size,
                             uint32_t *width, uint32_t *height)
{
    if (size < 20) return -1;
    
    if (data[0] != 0xFF || data[1] != 0xD8) {
        return -1;
    }
    
    *width = 0;
    *height = 0;
    
    return 0;
}

static resource_node_t* create_resource_node(const char *filename,
                                             const uint8_t *data,
                                             uint32_t size,
                                             resource_type_t type)
{
    resource_node_t *node = (resource_node_t *)kmalloc(sizeof(resource_node_t));
    if (!node) return NULL;
    
    memset(node, 0, sizeof(resource_node_t));
    
    simple_strncpy(node->metadata.filename, filename, sizeof(node->metadata.filename));
    
    if (type == RESOURCE_TYPE_IMAGE_BMP) {
        if (parse_png_header(data, size, &node->metadata.width, 
                            &node->metadata.height) == 0) {
            node->metadata.type = RESOURCE_TYPE_IMAGE_PNG;
            node->metadata.format = PIXEL_FORMAT_RGBA8888;
        } else if (parse_jpeg_header(data, size, &node->metadata.width,
                                     &node->metadata.height) == 0) {
            node->metadata.type = RESOURCE_TYPE_IMAGE_JPEG;
            node->metadata.format = PIXEL_FORMAT_RGB888;
        } else {
            node->metadata.type = RESOURCE_TYPE_IMAGE_BMP;
            node->metadata.format = PIXEL_FORMAT_BGR888;
        }
    }
    
    node->data = (uint8_t *)kmalloc(size);
    if (!node->data) {
        return NULL;
    }
    
    memcpy(node->data, data, size);
    node->metadata.size = size;
    node->metadata.id = resource_mgr.resource_count++;
    node->metadata.bpp = 32;
    node->ref_count = 1;
    node->last_accessed = 0;
    
    return node;
}

int resource_load_image(fat16_fs_t *fs, const char *filename,
                        uint32_t *out_id, image_t *out_image)
{
    if (!fs || !filename || !out_id || !out_image) {
        return -1;
    }
    
    resource_node_t *existing = resource_mgr.cache;
    while (existing) {
        if (simple_strcmp(existing->metadata.filename, filename) == 0) {
            existing->ref_count++;
            existing->last_accessed = 0;
            *out_id = existing->metadata.id;
            out_image->pixels = (uint32_t *)existing->data;
            out_image->width = existing->metadata.width;
            out_image->height = existing->metadata.height;
            out_image->format = existing->metadata.format;
            return 0;
        }
        existing = existing->next;
    }
    
    fat16_file_t file;
    if (fat16_open_file_path(fs, (char *)filename, &file) != 0) {
        screen_print("Resource: Failed to open ");
        screen_print(filename);
        screen_print("\n");
        return -1;
    }
    
    uint32_t file_size = file.file_size;
    uint8_t *buffer = (uint8_t *)kmalloc(file_size);
    if (!buffer) {
        screen_print("Resource: Out of memory\n");
        return -1;
    }
    
    uint32_t bytes_read = fat16_read_file(fs, &file, buffer, file_size);
    
    if (bytes_read != file_size) {
        screen_print("Resource: File read mismatch\n");
        return -1;
    }
    
    resource_node_t *node = create_resource_node(filename, buffer, file_size,
                                                 RESOURCE_TYPE_IMAGE_BMP);
    
    if (!node) {
        screen_print("Resource: Failed to create node\n");
        return -1;
    }
    
    if (resource_mgr.cache_size + node->metadata.size > resource_mgr.cache_max) {
        resource_manager_evict_lru();
    }
    
    node->next = resource_mgr.cache;
    resource_mgr.cache = node;
    resource_mgr.cache_size += node->metadata.size;
    
    *out_id = node->metadata.id;
    out_image->pixels = (uint32_t *)node->data;
    out_image->width = node->metadata.width;
    out_image->height = node->metadata.height;
    out_image->format = node->metadata.format;
    
    return 0;
}

image_t* resource_get_image(uint32_t resource_id)
{
    resource_node_t *node = resource_mgr.cache;
    while (node) {
        if (node->metadata.id == resource_id) {
            node->ref_count++;
            node->last_accessed = 0;
            
            static image_t img;
            img.pixels = (uint32_t *)node->data;
            img.width = node->metadata.width;
            img.height = node->metadata.height;
            img.format = node->metadata.format;
            return &img;
        }
        node = node->next;
    }
    return NULL;
}

void resource_release(uint32_t resource_id)
{
    resource_node_t *node = resource_mgr.cache;
    while (node) {
        if (node->metadata.id == resource_id) {
            if (node->ref_count > 0) {
                node->ref_count--;
            }
            return;
        }
        node = node->next;
    }
}

void resource_manager_evict_lru(void)
{
    if (!resource_mgr.cache) return;
    
    resource_node_t *current = resource_mgr.cache;
    resource_node_t *prev = NULL;
    resource_node_t *lru = NULL;
    resource_node_t *lru_prev = NULL;
    
    while (current) {
        if (current->ref_count == 0) {
            if (!lru || current->last_accessed < lru->last_accessed) {
                lru = current;
                lru_prev = prev;
            }
        }
        prev = current;
        current = current->next;
    }
    
    if (lru) {
        if (lru_prev) {
            lru_prev->next = lru->next;
        } else {
            resource_mgr.cache = lru->next;
        }
        
        resource_mgr.cache_size -= lru->metadata.size;
        /* Note: kmalloc doesn't support free, so we just unlink from cache */
    }
}

void resource_manager_cleanup(void)
{
    /* Note: kmalloc is linear allocator without free support
       Just unlink from cache and reset manager state */
    
    resource_mgr.cache = NULL;
    resource_mgr.cache_size = 0;
    resource_mgr.resource_count = 0;
}

void resource_manager_stats(void)
{
    screen_print("=== Resource Manager Stats ===\n");
    screen_print("Cached resources: ");
    
    char buf[16];
    int len = 0;
    uint32_t count = resource_mgr.resource_count;
    if (count == 0) buf[len++] = '0';
    else {
        uint32_t divisor = 1000000000;
        uint8_t started = 0;
        while (divisor > 0) {
            uint32_t digit = count / divisor;
            if (digit > 0 || started) {
                buf[len++] = '0' + digit;
                started = 1;
            }
            count %= divisor;
            divisor /= 10;
        }
    }
    buf[len] = '\0';
    screen_print(buf);
    screen_print("\n");
    
    screen_print("Cache used: ");
    uint32_t kb_used = resource_mgr.cache_size / 1024;
    len = 0;
    uint32_t temp = kb_used;
    if (temp == 0) buf[len++] = '0';
    else {
        uint32_t divisor = 10000;
        while (divisor > 0) {
            uint32_t digit = temp / divisor;
            if (digit > 0) {
                buf[len++] = '0' + digit;
            }
            temp %= divisor;
            if (divisor <= 1) break;
            divisor /= 10;
        }
    }
    buf[len] = '\0';
    screen_print(buf);
    screen_print(" KB\n");
}

int resource_preload_ui_assets(fat16_fs_t *fs)
{
    int loaded = 0;
    
    const char *assets[] = {
        "/resources/logo.bmp",
        "/resources/icon_calc.bmp",
        "/resources/icon_editor.bmp",
        "/resources/icon_snake.bmp"
    };
    
    uint32_t dummy_id;
    image_t dummy_img;
    
    uint32_t asset_count = sizeof(assets) / sizeof(assets[0]);
    for (uint32_t i = 0; i < asset_count; i++) {
        if (resource_load_image(fs, assets[i], &dummy_id, &dummy_img) == 0) {
            loaded++;
        }
    }
    
    return loaded;
}
