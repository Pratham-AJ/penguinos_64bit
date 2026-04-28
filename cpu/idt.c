#include <stdint.h>
#include "idt.h"
#include "isr.h"

static idt_entry_t idt[256];
static idt_ptr_t   idt_ptr;

void idt_set_gate(uint8_t num, uint64_t base, uint16_t selector, uint8_t flags)
{
    /* Split 64-bit address into low, mid, high parts */
    idt[num].offset_low  = (base & 0xFFFF);
    idt[num].offset_mid  = (base >> 16) & 0xFFFF;
    idt[num].offset_high = (base >> 32) & 0xFFFFFFFF;
    
    idt[num].selector = selector;
    idt[num].ist = 0;           /* IST = 0 (use RSP0) */
    idt[num].flags = flags;     /* Present | Type */
    idt[num].reserved = 0;
}

void idt_init(void)
{
    idt_ptr.limit = (sizeof(idt_entry_t) * 256) - 1;
    idt_ptr.base = (uint64_t)&idt;

    /* Clear IDT */
    uint8_t *ptr = (uint8_t *)&idt;
    for (uint32_t i = 0; i < sizeof(idt); i++) {
        ptr[i] = 0;
    }

    /* Install ISR handlers */
    isr_install();

    /* Load IDT */
    __asm__ volatile ("lidt (%0)" : : "r"(&idt_ptr));
}
