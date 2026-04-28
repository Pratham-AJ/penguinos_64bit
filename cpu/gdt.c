#include <stdint.h>
#include "gdt.h"

static gdt_entry_t gdt[3];
static gdt_ptr_t   gdt_ptr;

extern void gdt_flush(gdt_ptr_t *);

static void gdt_set_gate(
    int      num,
    uint16_t limit,
    uint8_t  flags,
    uint8_t  granularity
) {
    gdt[num].limit = limit;
    gdt[num].base_low = 0;
    gdt[num].base_mid = 0;
    gdt[num].flags = flags;
    gdt[num].granularity = granularity;
    gdt[num].base_high = 0;
}

void gdt_init(void)
{
    gdt_ptr.limit = (sizeof(gdt_entry_t) * 3) - 1;
    gdt_ptr.base  = (uint64_t)&gdt;

    /* NULL descriptor */
    gdt_set_gate(0, 0, 0x00, 0x00);
    
    /* 64-bit Code segment descriptor */
    /* Flags: Present(1), Privilege(0), Type(1), Executable(1), Direction(0), Readable(1) */
    /* Granularity: Granular(1), Long mode(1) */
    gdt_set_gate(1, 0xFFFF, 0x9A, 0xA0);
    
    /* 64-bit Data segment descriptor */
    /* Flags: Present(1), Privilege(0), Type(0), Writable(1) */
    gdt_set_gate(2, 0xFFFF, 0x92, 0xA0);

    gdt_flush(&gdt_ptr);
}
