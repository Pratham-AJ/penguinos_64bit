#include <stdint.h>
#include "keyboard.h"
#include "port.h"
#include "screen.h"
#include "irq.h"
#include "fb.h"
#include "calculator.h"
#include "texteditor.h"
#include "snake.h"
#include "partition.h"
#include "fat16.h"
#include "explorer.h"

/* ── Scancode tables ─────────────────────────────────────────── */
#define SCANCODE_A       0x1E
#define SCANCODE_J       0x24
#define SCANCODE_A_REL   0x9E
#define SCANCODE_J_REL   0xA4
#define SCANCODE_CTRL    0x1D
#define SCANCODE_CTRL_REL 0x9D

static const char scancode_map[128] = {
    0,  27, '1','2','3','4','5','6','7','8','9','0','-','=','\b',
    '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
    0,  'a','s','d','f','g','h','j','k','l',';','\'','`',
    0,  '\\','z','x','c','v','b','n','m',',','.','/', 0,
    '*', 0, ' ', 0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0
};

static const char scancode_map_shift[128] = {
    0,  27, '!','@','#','$','%','^','&','*','(',')','_','+','\b',
    '\t','Q','W','E','R','T','Y','U','I','O','P','{','}','\n',
    0,  'A','S','D','F','G','H','J','K','L',':','"','~',
    0,  '|','Z','X','C','V','B','N','M','<','>','?', 0,
    '*', 0, ' ', 0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0
};

static int shift_held       = 0;
static int ctrl_held        = 0;
static int key_a_held       = 0;
static int key_j_held       = 0;
static int extended_prefix  = 0;

/* Mode: 0=desktop 1=calculator 2=texteditor 3=snake */
static int mode = 0;

typedef struct {
    uint32_t x;
    uint32_t y;
    uint32_t w;
    uint32_t h;
} rect_t;

static rect_t icon_calc;
static rect_t icon_text;
static rect_t icon_snake;

static int mouse_available = 0;
static uint8_t mouse_packet[3];
static uint8_t mouse_cycle = 0;
static int32_t mouse_x = 0;
static int32_t mouse_y = 0;
static uint8_t mouse_left_held = 0;
static int desktop_needs_redraw = 0;

static int slen(const char *s)
{
    int n = 0;
    while (s[n]) n++;
    return n;
}

static int in_rect(uint32_t x, uint32_t y, rect_t r)
{
    return (x >= r.x && x < (r.x + r.w) && y >= r.y && y < (r.y + r.h));
}

static void launch_calculator(void);
static void launch_texteditor(void);
static void launch_snake(void);

/* ── Home screen ─────────────────────────────────────────────── */
static void draw_desktop_icon(rect_t box,
                              const char *title,
                              const char *shortcut,
                              uint32_t accent)
{
    fb_fill_rect(box.x + 3, box.y + 4, box.w, box.h, 0x070B12);
    fb_fill_rect(box.x, box.y, box.w, box.h, 0x132238);
    fb_draw_rect(box.x, box.y, box.w, box.h, accent);

    fb_fill_rect(box.x + 14, box.y + 12, box.w - 28, box.h - 44, 0x0B1525);
    fb_draw_rect(box.x + 14, box.y + 12, box.w - 28, box.h - 44, 0x2A3E55);
    fb_fill_rect(box.x + 18, box.y + 16, box.w - 36, 8, accent);

    fb_draw_string(box.x + 20, box.y + 28, shortcut, COLOR_WHITE, 0x0B1525);

    int tx = (int)box.x + (int)(box.w / 2) - (slen(title) * 9) / 2;
    if (tx < (int)box.x + 4) tx = (int)box.x + 4;
    fb_draw_string((uint32_t)tx, box.y + box.h - 22, title, COLOR_WHITE, 0x132238);
}

static void draw_cursor(uint32_t x, uint32_t y)
{
    static const uint8_t shape[12] = {
        0x80, 0xC0, 0xE0, 0xF0,
        0xF8, 0xFC, 0xD8, 0x98,
        0x18, 0x0C, 0x0C, 0x00
    };

    for (uint32_t row = 0; row < 12; row++) {
        for (uint32_t col = 0; col < 8; col++) {
            if (shape[row] & (0x80 >> col)) {
                uint32_t px = x + col;
                uint32_t py = y + row;
                if (px < fb.width && py < fb.height) {
                    fb_put_pixel(px, py, COLOR_WHITE);
                }
            }
        }
    }
}

static void draw_desktop(void)
{
    if (fb.width == 0 || fb.height == 0) {
        clear_screen();
        screen_print("PenguinOS desktop needs framebuffer mode\n");
        return;
    }

    /* Wallpaper gradient */
    for (uint32_t y = 0; y < fb.height; y++) {
        uint8_t shade = (uint8_t)(y * 20 / fb.height);
        uint32_t col = (uint32_t)((0x08 + shade) << 16) |
                       (uint32_t)((0x12 + shade) << 8) |
                       (uint32_t)(0x26 + shade * 2);
        fb_fill_rect(0, y, fb.width, 1, col);
    }

    fb_fill_rect(0, 0, fb.width, 34, 0x0C1523);
    fb_fill_rect(0, 34, fb.width, 1, 0x35516B);
    fb_draw_string(12, 12, "PenguinOS Desktop", COLOR_ACCENT, 0x0C1523);
    fb_draw_string(fb.width - 260, 12, "Mouse click or keys C/T/S", COLOR_WHITE, 0x0C1523);

    uint32_t icon_w = 140;
    uint32_t icon_h = 128;
    uint32_t gap = 26;
    uint32_t row_x = 40;
    uint32_t row_y = 96;

    icon_calc.x = row_x;
    icon_calc.y = row_y;
    icon_calc.w = icon_w;
    icon_calc.h = icon_h;

    icon_text.x = row_x + icon_w + gap;
    icon_text.y = row_y;
    icon_text.w = icon_w;
    icon_text.h = icon_h;

    icon_snake.x = row_x + (icon_w + gap) * 2;
    icon_snake.y = row_y;
    icon_snake.w = icon_w;
    icon_snake.h = icon_h;

    draw_desktop_icon(icon_calc, "Calculator", "C", 0xFFD166);
    draw_desktop_icon(icon_text, "Text Editor", "T", 0x70E1F5);
    draw_desktop_icon(icon_snake, "Snake", "S", 0x7AE582);

    fb_draw_logo_at((int32_t)fb.width - 260, 70);

    fb_fill_rect(0, fb.height - 32, fb.width, 32, 0x090F1A);
    fb_fill_rect(0, fb.height - 32, fb.width, 1, 0x2B4259);
    fb_draw_string(10, fb.height - 21,
                   "Q = close app   Text Editor: Ctrl+S save  Ctrl+O load  Ctrl+D delete",
                   COLOR_GRAY,
                   0x090F1A);

    draw_cursor((uint32_t)mouse_x, (uint32_t)mouse_y);
}

static void desktop_click(uint32_t x, uint32_t y)
{
    if (in_rect(x, y, icon_calc)) {
        launch_calculator();
    } else if (in_rect(x, y, icon_text)) {
        launch_texteditor();
    } else if (in_rect(x, y, icon_snake)) {
        launch_snake();
    }
}

/* ── Launchers ───────────────────────────────────────────────── */
static void launch_calculator(void)
{
    mode = 1;
    fb_clear(0x0A0F1E);
    fb_fill_rect(0, fb.height - 30, fb.width, 30, 0x0A0F1A);
    fb_fill_rect(0, fb.height - 30, fb.width, 1,  0x1A3040);
    fb_draw_string(8, fb.height - 20, "PenguinOS v1.13", COLOR_ACCENT, 0x0A0F1A);
    fb_draw_string(8 + 16 * 9, fb.height - 20,
                   "By Pratham, Tejas and Ayush", COLOR_WHITE, 0x0A0F1A);
    calculator_run();
}

static void launch_texteditor(void)
{
    mode = 2;
    fb_clear(0x0A0F1E);
    texteditor_run();
}

static void launch_snake(void)
{
    mode = 3;
    snake_run();
}

static void launch_explorer(void)
{
    mode = 4;
    fb_clear(0x0A0F1E);
    explorer_run();
}

/* ── Partition Menu ──────────────────────────────────────────── */
static void show_partition_menu(void)
{
    fb_clear(0x0A0F1E);
    fb_draw_string(20, 20, "Partition Selection", COLOR_ACCENT, 0x0A0F1E);
    fb_draw_string(20, 50, "Use arrow keys to select, Enter to confirm", COLOR_WHITE, 0x0A0F1E);

    int count = partition_get_count();
    int selected = 0;

    while (1) {
        fb_clear(0x0A0F1E);
        fb_draw_string(20, 20, "Partitions Found:", COLOR_ACCENT, 0x0A0F1E);

        for (int i = 0; i < count && i < 4; i++) {
            mbr_partition_entry_t *entry = partition_get_entry(i);
            if (!entry) continue;

            uint32_t color = (i == selected) ? 0xFFFFFF : 0x888888;
            uint32_t bg = (i == selected) ? 0x333366 : 0x0A0F1E;

            fb_fill_rect(10, 60 + i * 40, fb.width - 20, 35, bg);

            char buf[128];
            buf[0] = 0;
            for (int j = 0; buf[j]; j++);

            /* Simple partition display */
            fb_draw_string(20, 70 + i * 40, "Partition ", color, bg);
            fb_draw_char(20 + 10*8, 70 + i*40, (char)('0' + i), color, bg);
        }

        if (count == 0) {
            fb_draw_string(20, 100, "No partitions found", COLOR_RED, 0x0A0F1E);
            fb_draw_string(20, fb.height - 40, "Press ESC to go back", COLOR_WHITE, 0x0A0F1E);
        } else {
            fb_draw_string(20, fb.height - 40, "Up/Down to select, Enter to confirm, ESC to cancel", COLOR_WHITE, 0x0A0F1E);
        }
        break;  /* For now, just show and return */
    }

    draw_desktop();
}

/* ── Timer IRQ (IRQ0 ~18 Hz) ─────────────────────────────────── */
static void timer_irq_handler(registers_t *regs)
{
    (void)regs;
    if (mode == 2) texteditor_tick();
    if (mode == 3) snake_tick();
    if (mode == 4) explorer_tick();
    if (mode == 0 && desktop_needs_redraw) {
        desktop_needs_redraw = 0;
        draw_desktop();
    }
}

static int ps2_wait_write(void)
{
    for (uint32_t i = 0; i < 100000; i++) {
        if ((inb(0x64) & 0x02) == 0) return 0;
    }
    return -1;
}

static int ps2_wait_read(void)
{
    for (uint32_t i = 0; i < 100000; i++) {
        if (inb(0x64) & 0x01) return 0;
    }
    return -1;
}

static void mouse_write(uint8_t value)
{
    if (ps2_wait_write() != 0) return;
    outb(0x64, 0xD4);
    if (ps2_wait_write() != 0) return;
    outb(0x60, value);
}

static uint8_t mouse_read(void)
{
    if (ps2_wait_read() != 0) return 0;
    return inb(0x60);
}

static void mouse_init(void)
{
    uint8_t status;

    if (ps2_wait_write() != 0) return;
    outb(0x64, 0xA8);

    if (ps2_wait_write() != 0) return;
    outb(0x64, 0x20);
    status = mouse_read();

    status |= 0x02;
    status |= 0x01;

    if (ps2_wait_write() != 0) return;
    outb(0x64, 0x60);
    if (ps2_wait_write() != 0) return;
    outb(0x60, status);

    mouse_write(0xF6);
    (void)mouse_read();

    mouse_write(0xF4);
    mouse_available = (mouse_read() == 0xFA);

    mouse_cycle = 0;
    mouse_left_held = 0;
}

static void mouse_irq_handler(registers_t *regs)
{
    (void)regs;

    uint8_t data = inb(0x60);
    if (!mouse_available) return;

    if (mouse_cycle == 0 && (data & 0x08) == 0) {
        return;
    }

    mouse_packet[mouse_cycle++] = data;
    if (mouse_cycle < 3) return;
    mouse_cycle = 0;

    int32_t dx = (int8_t)mouse_packet[1];
    int32_t dy = (int8_t)mouse_packet[2];

    int32_t next_x = mouse_x + dx;
    int32_t next_y = mouse_y - dy;

    if (next_x < 0) next_x = 0;
    if (next_y < 0) next_y = 0;
    if (fb.width > 0 && next_x >= (int32_t)fb.width) next_x = (int32_t)fb.width - 1;
    if (fb.height > 0 && next_y >= (int32_t)fb.height) next_y = (int32_t)fb.height - 1;

    if (next_x != mouse_x || next_y != mouse_y) {
        mouse_x = next_x;
        mouse_y = next_y;
        if (mode == 0) desktop_needs_redraw = 1;
    }

    uint8_t left = mouse_packet[0] & 0x01;
    if (mode == 0 && left && !mouse_left_held) {
        desktop_click((uint32_t)mouse_x, (uint32_t)mouse_y);
        if (mode == 0) desktop_needs_redraw = 1;
    }
    mouse_left_held = left;
}

/* ── Scancode dispatcher ─────────────────────────────────────── */
static void handle_scancode(uint8_t scancode)
{
    if (scancode == 0xE0) { extended_prefix = 1; return; }

    if (extended_prefix) {
        extended_prefix = 0;
        if (mode == 3) snake_handle_scancode(scancode);
        return;
    }

    int released = (scancode & 0x80) != 0;
    uint8_t code = scancode & 0x7F;

    if (scancode == SCANCODE_A)     key_a_held = 1;
    if (scancode == SCANCODE_A_REL) key_a_held = 0;
    if (scancode == SCANCODE_J)     key_j_held = 1;
    if (scancode == SCANCODE_J_REL) key_j_held = 0;
    if (scancode == SCANCODE_CTRL)     { ctrl_held = 1; return; }
    if (scancode == SCANCODE_CTRL_REL) { ctrl_held = 0; return; }

    if (scancode == 0x2A || scancode == 0x36) { shift_held = 1; return; }
    if (scancode == 0xAA || scancode == 0xB6) { shift_held = 0; return; }

    if (!released && key_a_held && key_j_held) {
        if (mode != 1) launch_calculator();
        return;
    }

    if (released) return;

    char key = shift_held ? scancode_map_shift[code] : scancode_map[code];
    if (!key) return;

    if (mode == 1) {
        if (key == 'q' || key == 'Q') { mode = 0; draw_desktop(); }
        else calculator_handle_key(key);
        return;
    }
    if (mode == 2) {
        if (key == 'q' || key == 'Q') { mode = 0; draw_desktop(); }
        else if (ctrl_held && (key == 's' || key == 'S')) texteditor_save_current();
        else if (ctrl_held && (key == 'o' || key == 'O')) texteditor_load_current();
        else if (ctrl_held && (key == 'd' || key == 'D')) texteditor_delete_current();
        else texteditor_handle_key(key);
        return;
    }
    if (mode == 3) {
        if (key == 'q' || key == 'Q') { mode = 0; draw_desktop(); }
        return;
    }
    if (mode == 4) {
        if (key == 'q' || key == 'Q') { mode = 0; draw_desktop(); }
        else explorer_handle_key(key);
        return;
    }

    /* Desktop */
    if (key == 'c' || key == 'C') launch_calculator();
    else if (key == 't' || key == 'T') launch_texteditor();
    else if (key == 's' || key == 'S') launch_snake();
    else if (key == 'e' || key == 'E') launch_explorer();
    else if (key == 'p' || key == 'P') show_partition_menu();
}

/* ── IRQ plumbing ────────────────────────────────────────────── */
static void keyboard_irq_handler(registers_t *regs)
{
    (void)regs;
    keyboard_handler();
}

void keyboard_handler(void)
{
    uint8_t scancode = inb(0x60);
    handle_scancode(scancode);
}

void keyboard_on_key(char key) { (void)key; }

void keyboard_init(void)
{
    irq_install_handler(0, timer_irq_handler);
    irq_install_handler(1, keyboard_irq_handler);

    if (fb.width > 0 && fb.height > 0) {
        mouse_x = (int32_t)(fb.width / 2);
        mouse_y = (int32_t)(fb.height / 2);
        mouse_init();
        irq_install_handler(12, mouse_irq_handler);
        desktop_needs_redraw = 0;
        draw_desktop();
    }
}
