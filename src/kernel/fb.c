/* Copyright (c) 2026 Mason Maday */

#include <kernel/fb.h>
#include <kernel/font8x8.h>
#include <limine.h>
#include <stdio.h>
#include <string.h>

#define GLYPH_W 8
#define GLYPH_H 8
#define SCALE   2

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request fb_req = {
    .id = LIMINE_FRAMEBUFFER_REQUEST,
    .revision = 0
};

static struct limine_framebuffer* fb = NULL;
static uint32_t cursor_x = 0;
static uint32_t cursor_y = 0;

static uint32_t fg_color = 0;
static uint32_t bg_color = 0;
static uint32_t col_white = 0;
static uint32_t col_green = 0;
static uint32_t col_cyan = 0;
static uint32_t col_red = 0;

static uint32_t pack_rgb(uint8_t r, uint8_t g, uint8_t b) {
    uint32_t r_max = (fb->red_mask_size < 32) ? ((1u << fb->red_mask_size) - 1u) : 0xFFFFFFFFu;
    uint32_t g_max = (fb->green_mask_size < 32) ? ((1u << fb->green_mask_size) - 1u) : 0xFFFFFFFFu;
    uint32_t b_max = (fb->blue_mask_size < 32) ? ((1u << fb->blue_mask_size) - 1u) : 0xFFFFFFFFu;

    uint32_t r_val = ((uint32_t)r * r_max) / 255u;
    uint32_t g_val = ((uint32_t)g * g_max) / 255u;
    uint32_t b_val = ((uint32_t)b * b_max) / 255u;

    return (r_val << fb->red_mask_shift) |
           (g_val << fb->green_mask_shift) |
           (b_val << fb->blue_mask_shift);
}

static void put_pixel(uint32_t x, uint32_t y, uint32_t color) {
    if (!fb || x >= fb->width || y >= fb->height) {
        return;
    }

    uint8_t* dst = (uint8_t*)fb->address +
                   (size_t)y * (size_t)fb->pitch +
                   (size_t)x * (size_t)(fb->bpp / 8u);

    if (fb->bpp == 32) {
        *(uint32_t*)dst = color;
    } else if (fb->bpp == 24) {
        dst[0] = (uint8_t)(color & 0xFFu);
        dst[1] = (uint8_t)((color >> 8) & 0xFFu);
        dst[2] = (uint8_t)((color >> 16) & 0xFFu);
    } else if (fb->bpp == 16) {
        *(uint16_t*)dst = (uint16_t)color;
    }
}

static void scroll_if_needed(void) {
    uint32_t line_h = GLYPH_H * SCALE;
    if (cursor_y + line_h <= fb->height) {
        return;
    }

    size_t row_bytes = (size_t)line_h * (size_t)fb->pitch;
    size_t total_bytes = (size_t)fb->height * (size_t)fb->pitch;
    uint8_t* base = (uint8_t*)fb->address;

    memmove(base, base + row_bytes, total_bytes - row_bytes);

    uint32_t clear_y_start = fb->height - line_h;
    for (uint32_t y = clear_y_start; y < fb->height; y++) {
        for (uint32_t x = 0; x < fb->width; x++) {
            put_pixel(x, y, bg_color);
        }
    }

    cursor_y = clear_y_start;
}

static void draw_glyph(uint32_t gx, uint32_t gy, char c, uint32_t fg, uint32_t bg) {
    unsigned char uc = (unsigned char)c;
    const uint8_t* glyph = (uc < 128u) ? font8x8_basic[uc] : font8x8_basic['?'];

    for (uint32_t row = 0; row < GLYPH_H; row++) {
        uint8_t bits = glyph[row];
        for (uint32_t col = 0; col < GLYPH_W; col++) {
            bool set = ((bits >> (7u - col)) & 1u) != 0;
            uint32_t px_color = set ? fg : bg;
            for (uint32_t sy = 0; sy < SCALE; sy++) {
                for (uint32_t sx = 0; sx < SCALE; sx++) {
                    put_pixel(gx + col * SCALE + sx, gy + row * SCALE + sy, px_color);
                }
            }
        }
    }
}

void fb_init(void) {
    if (fb_req.response == NULL || fb_req.response->framebuffer_count == 0) {
        return;
    }

    fb = fb_req.response->framebuffers[0];
    bg_color = pack_rgb(12, 14, 18);
    fg_color = pack_rgb(220, 224, 232);
    col_white = pack_rgb(235, 240, 245);
    col_green = pack_rgb(80, 225, 110);
    col_cyan = pack_rgb(95, 205, 245);
    col_red = pack_rgb(240, 85, 85);

    cursor_x = 8;
    cursor_y = 8;
    fb_clear(bg_color);
}

bool fb_ready(void) {
    return fb != NULL;
}

void fb_clear(uint32_t color) {
    if (!fb) {
        return;
    }
    bg_color = color;
    for (uint32_t y = 0; y < fb->height; y++) {
        for (uint32_t x = 0; x < fb->width; x++) {
            put_pixel(x, y, color);
        }
    }
    cursor_x = 8;
    cursor_y = 8;
}

void fb_putc(char c) {
    if (!fb) {
        return;
    }

    uint32_t adv_x = GLYPH_W * SCALE;
    uint32_t adv_y = GLYPH_H * SCALE;

    if (c == '\n') {
        cursor_x = 8;
        cursor_y += adv_y;
        scroll_if_needed();
        return;
    }

    if (c == '\r') {
        cursor_x = 8;
        return;
    }

    if (c == '\t') {
        cursor_x += adv_x * 4u;
    } else {
        if (cursor_x + adv_x > fb->width) {
            cursor_x = 8;
            cursor_y += adv_y;
            scroll_if_needed();
        }
        draw_glyph(cursor_x, cursor_y, c, fg_color, bg_color);
        cursor_x += adv_x;
    }

    scroll_if_needed();
}

void fb_puts(const char* s) {
    if (!fb || !s) {
        return;
    }
    while (*s) {
        fb_putc(*s++);
    }
}

static void print_tag(const char* tag, uint32_t tag_color, const char* msg) {
    if (!fb) {
        kprintf("[%s] %s\n", tag, msg);
        return;
    }

    uint32_t adv_x = GLYPH_W * SCALE;
    uint32_t adv_y = GLYPH_H * SCALE;
    cursor_x = 8;
    scroll_if_needed();

    draw_glyph(cursor_x, cursor_y, '[', col_white, bg_color);
    cursor_x += adv_x;
    draw_glyph(cursor_x, cursor_y, ' ', col_white, bg_color);
    cursor_x += adv_x;

    for (const char* p = tag; *p; p++) {
        draw_glyph(cursor_x, cursor_y, *p, tag_color, bg_color);
        cursor_x += adv_x;
    }

    draw_glyph(cursor_x, cursor_y, ' ', col_white, bg_color);
    cursor_x += adv_x;
    draw_glyph(cursor_x, cursor_y, ']', col_white, bg_color);
    cursor_x += adv_x;
    draw_glyph(cursor_x, cursor_y, ' ', col_white, bg_color);
    cursor_x += adv_x;

    uint32_t saved_fg = fg_color;
    fg_color = col_white;
    for (const char* p = msg; *p; p++) {
        if (*p == '\n') {
            break;
        }
        fb_putc(*p);
    }
    fg_color = saved_fg;

    cursor_x = 8;
    cursor_y += adv_y;
    scroll_if_needed();

    kprintf("[  %s  ] %s\n", tag, msg);
}

void klog_ok(const char* msg) {
    print_tag("OK", col_green, msg);
}

void klog_info(const char* msg) {
    print_tag("INFO", col_cyan, msg);
}

void klog_fail(const char* msg) {
    print_tag("FAIL", col_red, msg);
}
