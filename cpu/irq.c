#include <stdint.h>
#include "irq.h"
#include "idt.h"
#include "port.h"

#define PIC1_CMD  0x20
#define PIC1_DATA 0x21
#define PIC2_CMD  0xA0
#define PIC2_DATA 0xA1
#define PIC_EOI   0x20

static irq_handler_t irq_handlers[16];

static void pic_remap(void)
{
    /* Save existing IRQ masks (BIOS/GRUB usually leaves only the lines
     * we actually want enabled). */
    uint8_t m1 = inb(PIC1_DATA);
    uint8_t m2 = inb(PIC2_DATA);

    /* ICW1: start initialization sequence (cascade, ICW4 needed) */
    outb(PIC1_CMD,  0x11); io_wait();
    outb(PIC2_CMD,  0x11); io_wait();
    /* ICW2: vector offsets - master IRQ0..7 -> 0x20..0x27, slave IRQ8..15 -> 0x28..0x2F */
    outb(PIC1_DATA, 0x20); io_wait();
    outb(PIC2_DATA, 0x28); io_wait();
    /* ICW3: tell master that slave PIC is at IRQ2 (0000 0100); tell slave its cascade id (0000 0010) */
    outb(PIC1_DATA, 0x04); io_wait();
    outb(PIC2_DATA, 0x02); io_wait();
    /* ICW4: 8086/88 mode */
    outb(PIC1_DATA, 0x01); io_wait();
    outb(PIC2_DATA, 0x01); io_wait();

    /* Restore the previously saved masks. */
    outb(PIC1_DATA, m1);
    outb(PIC2_DATA, m2);
}

void irq_init(void)
{
    /* Remap the PIC so hardware IRQs land on IDT vectors 32..47 instead of
     * the CPU exception range 0x08..0x0F + 0x70..0x77. Without this, the
     * very first timer tick after `sti` is dispatched as a #DF and the
     * machine resets - giving a black screen on VirtualBox. */
    pic_remap();

    idt_set_gate(32, (uint64_t)irq0,  0x08, 0x8E);
    idt_set_gate(33, (uint64_t)irq1,  0x08, 0x8E);
    idt_set_gate(34, (uint64_t)irq2,  0x08, 0x8E);
    idt_set_gate(35, (uint64_t)irq3,  0x08, 0x8E);
    idt_set_gate(36, (uint64_t)irq4,  0x08, 0x8E);
    idt_set_gate(37, (uint64_t)irq5,  0x08, 0x8E);
    idt_set_gate(38, (uint64_t)irq6,  0x08, 0x8E);
    idt_set_gate(39, (uint64_t)irq7,  0x08, 0x8E);
    idt_set_gate(40, (uint64_t)irq8,  0x08, 0x8E);
    idt_set_gate(41, (uint64_t)irq9,  0x08, 0x8E);
    idt_set_gate(42, (uint64_t)irq10, 0x08, 0x8E);
    idt_set_gate(43, (uint64_t)irq11, 0x08, 0x8E);
    idt_set_gate(44, (uint64_t)irq12, 0x08, 0x8E);
    idt_set_gate(45, (uint64_t)irq13, 0x08, 0x8E);
    idt_set_gate(46, (uint64_t)irq14, 0x08, 0x8E);
    idt_set_gate(47, (uint64_t)irq15, 0x08, 0x8E);
}

void irq_install_handler(uint8_t irq, irq_handler_t handler)
{
    irq_handlers[irq] = handler;
}

void irq_uninstall_handler(uint8_t irq)
{
    irq_handlers[irq] = 0;
}


void irq_handler(uint32_t irq_num, registers_t *regs)
{
    irq_handler_t handler = irq_handlers[irq_num];
    if (handler) {
        handler(regs);
    }

    if (irq_num >= 8) {
        outb(PIC2_CMD, PIC_EOI);
    }
    outb(PIC1_CMD, PIC_EOI);
}
