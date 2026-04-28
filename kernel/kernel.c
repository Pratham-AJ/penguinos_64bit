#include <stdint.h>
#include "screen.h"
#include "gdt.h"
#include "idt.h"
#include "irq.h"
#include "keyboard.h"
#include "fb.h"
#include "multiboot.h"
#include "ata.h"
#include "partition.h"
#include "fat16.h"
#include "texteditor.h"
#include "desktop.h"
#include "boot_animation.h"

fat16_fs_t g_fs;

typedef struct {
    uint64_t addr;
    uint32_t width;
    uint32_t height;
    uint32_t pitch;
    uint8_t bpp;
} boot_fb_info_t;

static int get_framebuffer_info(uint64_t magic, uint64_t addr, boot_fb_info_t *out)
{
    if (!out) return 0;

    if (magic == MULTIBOOT_MAGIC) {
        multiboot_info_t *mbi = (multiboot_info_t *)addr;
        if (mbi &&
            (mbi->flags & MULTIBOOT_FLAG_FRAMEBUFFER) &&
            mbi->framebuffer_type == 1 &&
            mbi->framebuffer_addr != 0 &&
            mbi->framebuffer_width > 0 &&
            mbi->framebuffer_height > 0)
        {
            out->addr = mbi->framebuffer_addr;
            out->width = mbi->framebuffer_width;
            out->height = mbi->framebuffer_height;
            out->pitch = mbi->framebuffer_pitch;
            out->bpp = mbi->framebuffer_bpp;
            return 1;
        }
        return 0;
    }

    if (magic == MULTIBOOT2_BOOTLOADER_MAGIC) {
        multiboot2_info_t *mbi2 = (multiboot2_info_t *)addr;
        if (!mbi2 || mbi2->total_size < 16) return 0;

        uint64_t base = addr;
        uint64_t end = base + mbi2->total_size;
        uint64_t p = base + 8;

        while (p + sizeof(multiboot2_tag_t) <= end) {
            multiboot2_tag_t *tag = (multiboot2_tag_t *)p;
            if (tag->size < 8) break;

            if (tag->type == MULTIBOOT2_TAG_TYPE_END) {
                break;
            }

            if (tag->type == MULTIBOOT2_TAG_TYPE_FRAMEBUFFER &&
                tag->size >= sizeof(multiboot2_tag_framebuffer_t))
            {
                multiboot2_tag_framebuffer_t *fb_tag = (multiboot2_tag_framebuffer_t *)tag;
                if (fb_tag->framebuffer_type == 1 &&
                    fb_tag->framebuffer_addr != 0 &&
                    fb_tag->framebuffer_width > 0 &&
                    fb_tag->framebuffer_height > 0)
                {
                    out->addr = fb_tag->framebuffer_addr;
                    out->width = fb_tag->framebuffer_width;
                    out->height = fb_tag->framebuffer_height;
                    out->pitch = fb_tag->framebuffer_pitch;
                    out->bpp = fb_tag->framebuffer_bpp;
                    return 1;
                }
            }

            /* Multiboot2 tags are 8-byte aligned. */
            p += (tag->size + 7) & ~7ULL;
        }
    }

    return 0;
}

void kernel_main(uint64_t magic, uint64_t addr)
{
    /* Try to print immediately before any initialization */
    clear_screen();
    screen_print("START\n");
    
    gdt_init();
    screen_print("GDT OK\n");
    
    idt_init();
    screen_print("IDT OK\n");
    
    irq_init();
    screen_print("IRQ OK\n");

    if (magic != MULTIBOOT_MAGIC && magic != MULTIBOOT2_BOOTLOADER_MAGIC) {
        clear_screen();
        screen_print("PENGUIN OS 64-bit\n");
        screen_print("Error: bad multiboot magic\n");
        keyboard_init();
        __asm__ volatile ("sti");
        while (1) { __asm__ volatile ("hlt"); }
    }

    int got_fb = 0;
    boot_fb_info_t fb_info;

    if (get_framebuffer_info(magic, addr, &fb_info))
    {
        fb_init(fb_info.addr,
                fb_info.width,
                fb_info.height,
                fb_info.pitch,
                fb_info.bpp);
        fb_draw_boot_animation();
        got_fb = 1;
    }

    if (!got_fb) {
        clear_screen();
        screen_print("PENGUIN OS 64-bit\n");
        screen_print("VGA text mode (no framebuffer)\n");
        screen_print("Hint: run with -vga vmware or check grub.cfg\n");
    }

    ata_init();

    if (partition_init() == 0) {
        if (partition_auto_select() >= 0) {
            screen_print("Partition found and selected\n");
        }
    }

    if (fat16_init(&g_fs) == 0) {
        fat16_set_partition_offset(&g_fs, partition_get_offset());
        texteditor_set_filesystem(&g_fs);
        screen_print("FAT32 file system initialized!\n");
        
        /* Initialize modern desktop with professional assets */
        boot_animation_init();
        if (desktop_init(&g_fs) == 0) {
            desktop_draw();
            screen_print("Modern desktop initialized!\n");
        } else {
            screen_print("Desktop initialization failed\n");
        }
    } else {
        texteditor_set_filesystem(0);
        screen_print("Failed to initialize FAT16\n");
    }

    keyboard_init();
    __asm__ volatile ("sti");

    while (1) {
        __asm__ volatile ("hlt");
    }
}
