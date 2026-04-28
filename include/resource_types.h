#ifndef RESOURCE_TYPES_H
#define RESOURCE_TYPES_H

#include <stdint.h>

/* Resource types */
typedef enum {
    RESOURCE_TYPE_IMAGE_PNG = 1,
    RESOURCE_TYPE_IMAGE_JPEG = 2,
    RESOURCE_TYPE_IMAGE_BMP = 3,
    RESOURCE_TYPE_PALETTE = 4,
    RESOURCE_TYPE_FONT = 5,
    RESOURCE_TYPE_DATA = 6
} resource_type_t;

/* Pixel format */
typedef enum {
    PIXEL_FORMAT_RGB888 = 0,      /* 24-bit RGB */
    PIXEL_FORMAT_RGBA8888 = 1,    /* 32-bit RGBA */
    PIXEL_FORMAT_BGR888 = 2,      /* 24-bit BGR */
    PIXEL_FORMAT_BGRA8888 = 3     /* 32-bit BGRA */
} pixel_format_t;

/* Resource metadata */
typedef struct {
    uint32_t id;                  /* Unique resource ID */
    uint32_t width;               /* Image width in pixels */
    uint32_t height;              /* Image height in pixels */
    uint16_t bpp;                 /* Bits per pixel */
    pixel_format_t format;
    resource_type_t type;
    uint32_t size;                /* Data size in bytes */
    uint32_t timestamp;           /* File modification time */
    char filename[64];            /* Original filename */
} resource_metadata_t;

/* Cached resource */
typedef struct resource_node {
    resource_metadata_t metadata;
    uint8_t *data;                /* Pixel data in memory */
    uint32_t ref_count;           /* Reference counter */
    uint32_t last_accessed;       /* Timestamp of last access */
    struct resource_node *next;
} resource_node_t;

/* Resource manager state */
typedef struct {
    resource_node_t *cache;       /* Linked list of cached resources */
    uint32_t cache_size;          /* Total bytes in cache */
    uint32_t cache_max;           /* Max cache size */
    uint32_t resource_count;      /* Number of resources loaded */
} resource_manager_t;

/* Image data structure */
typedef struct {
    uint32_t *pixels;             /* RGBA pixel data */
    uint32_t width;
    uint32_t height;
    pixel_format_t format;
} image_t;

#endif
