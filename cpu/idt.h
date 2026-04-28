#ifndef IDT_H
#define IDT_H

#include <stdint.h>

/* 64-bit IDT entry - 16 bytes */
typedef struct {
    uint16_t offset_low;    /* Low 16 bits of handler address */
    uint16_t selector;      /* Code segment selector */
    uint8_t  ist;           /* IST (Interrupt Stack Table) */
    uint8_t  flags;         /* Flags byte */
    uint16_t offset_mid;    /* Middle 16 bits of handler address */
    uint32_t offset_high;   /* High 32 bits of handler address */
    uint32_t reserved;      /* Reserved */
} __attribute__((packed)) idt_entry_t;

/* IDT pointer structure */
typedef struct {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed)) idt_ptr_t;

void idt_init(void);
void idt_set_gate(uint8_t num, uint64_t base, uint16_t selector, uint8_t flags);

#endif 
