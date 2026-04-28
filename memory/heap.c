#include <stdint.h>
#include "heap.h"
#include <stddef.h>

static uint32_t heap_start;
static uint32_t heap_end;
static uint32_t heap_current;

void heap_init(uint32_t start, uint32_t size)
{
    heap_start   = start;
    heap_end     = start + size;
    heap_current = start;
}

void *kmalloc(uint32_t size)
{
    if (heap_current + size > heap_end) {
        return 0;
    }
    void *addr = (void *)heap_current;
    heap_current += size;
    return addr;
}

/* String functions needed by libc */
void *memmove(void *dest, const void *src, size_t num)
{
    uint8_t *d = (uint8_t *)dest;
    const uint8_t *s = (const uint8_t *)src;

    if (d < s) {
        for (size_t i = 0; i < num; i++) {
            d[i] = s[i];
        }
    } else {
        for (size_t i = num; i > 0; i--) {
            d[i - 1] = s[i - 1];
        }
    }
    return dest;
}

