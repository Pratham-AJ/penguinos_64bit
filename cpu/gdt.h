#ifndef GDT_H
#define GDT_H

#include <stdint.h>

/* 64-bit GDT entry */
typedef struct {
    uint16_t limit;
    uint16_t base_low;
    uint8_t  base_mid;
    uint8_t  flags;
    uint8_t  granularity;
    uint8_t  base_high;
} __attribute__((packed)) gdt_entry_t;

/* GDT pointer structure */
typedef struct {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed)) gdt_ptr_t;

void gdt_init(void);

#endif
