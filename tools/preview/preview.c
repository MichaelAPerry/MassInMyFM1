/* SPDX-License-Identifier: MIT */
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { B_FX, B_SEL, B_ENV, B_LFO, B_EDIT, B_GLO, B_HOME, B_SAVE, B_ARP,
       B_SEQ, B_PLAY, B_REC, B_OCTDN, B_OCTUP, NB };
enum { EN_SELECT, EN_ALGO, EN_PRESET, EN_K1, EN_K2, EN_K3, EN_K4, NE };
enum { OBJ_SETTINGS, NKEYS = 27, LCD_SIZE = 240, CANVAS_ROWS = 144 };
#define RGB(r,g,b) ((uint16_t)((((r)>>3)<<11) | (((g)>>2)<<5) | ((b)>>3)))
#define C_BLACK 0u
#define C_WHITE 0xffffu

static uint32_t buttons;
static int32_t encoders[NE];
static uint8_t store[32];
static uint32_t stored;
uint32_t plat_buttons(void) { return buttons; }
int32_t plat_enc(int role)
{
    int32_t delta = encoders[role];
    encoders[role] = 0;
    return delta;
}
int plat_store_load(uint32_t obj, void *dst, uint32_t max)
{
    assert(obj == OBJ_SETTINGS);
    if (!stored) return -1;
    if (max > stored) max = stored;
    memcpy(dst, store, max);
    return (int)max;
}
int plat_store_save(uint32_t obj, const void *src, uint32_t len)
{
    assert(obj == OBJ_SETTINGS && len <= sizeof store);
    memcpy(store, src, len);
    stored = len;
    return 0;
}
void plat_leds(uint32_t b, uint32_t k) { (void)b; (void)k; }
void touch_on(int on) { (void)on; }
void touch_poll(void) {}
uint32_t touch_keys(void) { return 0; }

static int32_t clamp(int32_t v, int32_t lo, int32_t hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

typedef struct {
    uint8_t h, pad, first, last;
    const uint8_t *adv, *bw;
    const uint16_t *off;
    const uint8_t *data;
} felucca_font_t;
#include "barlow.h"

static uint16_t screen[LCD_SIZE][LCD_SIZE], canvas[CANVAS_ROWS * LCD_SIZE];
static uint32_t width, height, blits, cuts;
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t color)
{
    assert(x + w <= LCD_SIZE && y + h <= LCD_SIZE);
    for (uint32_t row = y; row < y + h; ++row)
        for (uint32_t col = x; col < x + w; ++col)
            screen[row][col] = color;
}
static void cv_begin(uint32_t w, uint32_t h, uint16_t bg)
{
    if (w * h > CANVAS_ROWS * LCD_SIZE) {
        h = CANVAS_ROWS * LCD_SIZE / w;
        ++cuts;
    }
    width = w;
    height = h;
    for (uint32_t i = 0; i < w * h; ++i) canvas[i] = bg;
}
static void cv_blit(uint32_t x, uint32_t y)
{
    assert(x + width <= LCD_SIZE && y + height <= LCD_SIZE);
    for (uint32_t i = 0; i < height; ++i)
        memcpy(&screen[y + i][x], &canvas[i * width], width * sizeof *canvas);
    ++blits;
}
static void cv_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color)
{
    int32_t right = clamp(x + w, 0, (int32_t)width);
    int32_t bottom = clamp(y + h, 0, (int32_t)height);
    for (int32_t row = clamp(y, 0, bottom); row < bottom; ++row)
        for (int32_t col = clamp(x, 0, right); col < right; ++col)
            canvas[row * width + col] = color;
}
static unsigned glyph_index(const felucca_font_t *f, unsigned ch)
{
    if (ch < f->first || ch > f->last) ch = '?';
    return ch - f->first;
}
static uint16_t blend565(uint16_t bg, uint16_t fg, unsigned alpha)
{
    unsigned r = ((fg >> 11) * alpha + (bg >> 11) * (15 - alpha)) / 15;
    unsigned g = (((fg >> 5) & 63) * alpha + ((bg >> 5) & 63) * (15 - alpha)) / 15;
    unsigned b = ((fg & 31) * alpha + (bg & 31) * (15 - alpha)) / 15;
    return (uint16_t)((r << 11) | (g << 5) | b);
}
static int32_t cv_text(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    for (; *s; ++s) {
        unsigned i = glyph_index(f, (uint8_t)*s);
        const uint8_t *glyph = f->data + f->off[i];
        int left = x - f->pad + glyph[0], top = y + glyph[1];
        unsigned stride = (f->bw[i] + 1u) / 2u;
        for (unsigned row = 0; row < glyph[2]; ++row) {
            for (unsigned col = 0; col < f->bw[i]; ++col) {
                int px = left + (int)col, py = top + (int)row;
                unsigned pair = glyph[3 + row * stride + col / 2];
                unsigned alpha = col % 2 ? pair & 15 : pair >> 4;
                if ((unsigned)px < width && (unsigned)py < height && alpha) {
                    uint16_t *pixel = &canvas[py * width + px];
                    *pixel = blend565(*pixel, c, alpha);
                }
            }
        }
        x += f->adv[i];
    }
    return x;
}

#include "../../app/app.c"

static void tap(unsigned button)
{
    buttons = 1u << button;
    app_frame();
    buttons = 0;
    app_frame();
}

static void turn(int role, int32_t delta)
{
    encoders[role] = delta;
    app_frame();
}

static void shot(const char *dir, const char *name)
{
    char path[256];
    int len = snprintf(path, sizeof path, "%s/%s.rgb", dir, name);
    assert(len > 0 && (size_t)len < sizeof path);
    FILE *out = fopen(path, "wb");
    if (!out) { perror(path); exit(1); }
    for (unsigned y = 0; y < LCD_SIZE; ++y) {
        uint8_t row[LCD_SIZE * 3];
        for (unsigned x = 0; x < LCD_SIZE; ++x) {
            uint16_t c = screen[y][x];
            row[3 * x] = (uint8_t)((c >> 11) * 255 / 31);
            row[3 * x + 1] = (uint8_t)(((c >> 5) & 63) * 255 / 63);
            row[3 * x + 2] = (uint8_t)((c & 31) * 255 / 31);
        }
        if (fwrite(row, 1, sizeof row, out) != sizeof row) { perror(path); exit(1); }
    }
    if (fclose(out)) { perror(path); exit(1); }
}

static void audio(unsigned blocks)
{
    int32_t lr[512];
    while (blocks--) app_render(lr, 256, 4096);
    app_frame();
}

int main(int argc, char **argv)
{
    if (argc != 2) return 1;
    const char *dir = argv[1];
    app_init();
    app_ui_init();
    app_frame();
    shot(dir, "missa");
    unsigned before = blits;
    app_frame();
    assert(blits == before);
    tap(B_SEL);
    tap(B_EDIT);
    shot(dir, "calendarium-black");
    tap(B_OCTUP);
    shot(dir, "calendarium");
    turn(EN_SELECT, 40);
    shot(dir, "calendarium-rose");
    turn(EN_SELECT, 12);
    shot(dir, "calendarium-white");
    turn(EN_SELECT, 91);
    shot(dir, "calendarium-red");
    tap(B_OCTDN);
    assert(settings.day == 25);
    tap(B_SEL);
    shot(dir, "cantus-stopped");
    tap(B_PLAY);
    audio(20);
    shot(dir, "cantus-playing");
    before = blits;
    audio(34);
    assert(blits == before + 1);
    shot(dir, "cantus-next-note");
    tap(B_PLAY);
    shot(dir, "cantus-paused");
    before = blits;
    audio(60);
    assert(blits == before);
    tap(B_PLAY);
    audio(6350);
    assert(!player.playing);
    shot(dir, "cantus-complete");
    turn(EN_K1, 1);
    shot(dir, "cantus-hymn");
    turn(EN_PRESET, 1);
    tap(B_PLAY);
    audio(30);
    shot(dir, "cantus-soprano");
    tap(B_REC);
    turn(EN_PRESET, 1);
    tap(B_FX);
    turn(EN_ALGO, -3);
    shot(dir, "cantus-alto");
    turn(EN_PRESET, 1);
    tap(B_FX);
    shot(dir, "cantus-tenor");
    turn(EN_PRESET, 1);
    shot(dir, "cantus-bass");
    turn(EN_K1, 1);
    shot(dir, "cantus-practice");
    tap(B_SEL);
    shot(dir, "rosarium");
    tap(B_PLAY);
    tap(B_PLAY);
    shot(dir, "rosarium-our-father");
    turn(EN_SELECT, 14);
    tap(B_EDIT);
    shot(dir, "rosarium-decade");
    tap(B_EDIT);
    turn(EN_SELECT, 14);
    shot(dir, "rosarium-sorrowful");
    tap(B_EDIT);
    turn(EN_SELECT, 100);
    shot(dir, "rosarium-closing");
    tap(B_SEQ);
    shot(dir, "rosarium-concluding-prayer");
    assert(cuts == 0);
    printf("Preview: 0 canvas cuts; idle, note advance, pause and completion checks passed\n");
    return 0;
}
