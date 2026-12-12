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
static uint32_t stored, now_ms;
static unsigned store_writes;
static int fail_save;
uint32_t plat_ms(void) { return now_ms; }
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
    if (fail_save) return -1;
    ++store_writes;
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
struct layout_box {
    int left, top, right, bottom;
    const char *figure;
    char label[128];
};

static struct layout_strip {
    struct layout_box boxes[40];
    unsigned count;
} strips[2];

static struct layout_strip *layout;
static struct layout_box *figure;
static int layout_offset;
static int active_center, active_caption_y;

static struct layout_box *layout_box(const char *label, const char *name)
{
    assert(layout->count < sizeof layout->boxes / sizeof *layout->boxes);
    struct layout_box *box = &layout->boxes[layout->count++];
    *box = (struct layout_box){.left = 1000, .top = 1000, .figure = name};
    if (label) snprintf(box->label, sizeof box->label, "%s", label);
    return box;
}

static void layout_extend(struct layout_box *box, int x, int y, int w, int h)
{
    y += layout_offset;
    if (x < box->left) box->left = x;
    if (y < box->top) box->top = y;
    if (x + w > box->right) box->right = x + w;
    if (y + h > box->bottom) box->bottom = y + h;
}

static void layout_figure(const char *name)
{
    assert(!name || !figure);
    figure = name ? layout_box(NULL, name) : NULL;
}

#define CHURCH_FIGURE(name) layout_figure(name)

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
    assert(!figure);
    layout = &strips[h == CANVAS_ROWS];
    layout->count = 0;
    layout_offset = h == CANVAS_ROWS ? LCD_SIZE - CANVAS_ROWS : 0;
    if (layout_offset) active_center = -1;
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
    if (figure && w > 0 && h > 0) layout_extend(figure, x, y, w, h);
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
    struct layout_box *box = figure ? figure : layout_box(s, NULL);
    int text_start = x;
    if (*s == ' ') text_start += f->adv[0];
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
                if (alpha) layout_extend(box, px, py, 1, 1);
                if ((unsigned)px < width && (unsigned)py < height && alpha) {
                    uint16_t *pixel = &canvas[py * width + px];
                    *pixel = blend565(*pixel, c, alpha);
                }
            }
        }
        x += f->adv[i];
    }
    if (figure && strcmp(figure->figure, "caption") == 0 && c == RGB(255, 214, 126)) {
        assert(active_center == -1);
        active_center = (text_start + x) / 2;
        active_caption_y = y + layout_offset;
    }
    return x;
}

#define MISSA_FRESH_DATE_Y 2026
#define MISSA_FRESH_DATE_M 11
#define MISSA_FRESH_DATE_D 2
#include "../../app/app.c"

static void check_layout(const char *capture)
{
    const struct layout_box *boxes[80];
    unsigned count = 0;
    for (unsigned strip = 0; strip < 2; ++strip)
        for (unsigned i = 0; i < strips[strip].count; ++i)
            boxes[count++] = &strips[strip].boxes[i];
    unsigned dots = 0;
    for (unsigned i = 0; i < count; ++i) {
        const struct layout_box *text = boxes[i];
        bool dot = text->figure && strcmp(text->figure, "word dot") == 0;
        bool caption = text->figure && strcmp(text->figure, "caption") == 0;
        if (text->left >= text->right) continue;
        assert(text->left >= 0 && text->right <= LCD_SIZE);
        assert(text->top >= 0 && text->bottom <= LCD_SIZE);
        if (text->figure && strcmp(text->figure, "rosary") == 0)
            assert(text->bottom <= LCD_SIZE - 6);
        if (text->figure && !dot && !caption) continue;
        const char *label = text->figure ? text->figure : text->label;
        if (dot) {
            ++dots;
            assert(text->right - text->left == 5 && text->bottom - text->top == 5);
            assert(active_center >= 0);
            int lift = active_caption_y - (text->top + 2);
            assert(lift >= 0 && lift <= 3);
            assert(screen[text->top + 2][text->left + 2] == CHURCH_LIGHT);
        }
        if (caption && settings.mode == 2) {
            for (unsigned j = 0; j < count; ++j) {
                const struct layout_box *other = boxes[j];
                if (other->figure && (!strcmp(other->figure, "staff") || !strcmp(other->figure, "notes")))
                    assert(other->bottom <= text->top);
                if (strstr(other->label, " bpm / "))
                    assert(text->bottom + 3 <= other->top);
            }
        }
        for (int y = text->top; y < text->bottom; ++y) {
            int edge = church_inner_edge(y) + 5;
            if (y < 5 || y >= LCD_SIZE - 5 || text->left < edge ||
                text->right > LCD_SIZE - edge) {
                fprintf(stderr, "%s: '%s' crosses layout margin (%d,%d to %d,%d)\n",
                        capture, label, text->left, text->top, text->right, text->bottom);
                exit(1);
            }
        }
        for (unsigned j = 0; j < count; ++j) {
            const struct layout_box *other = boxes[j];
            if (i == j || other->left >= other->right) continue;
            if (text->left < other->right && other->left < text->right &&
                text->top < other->bottom && other->top < text->bottom) {
                fprintf(stderr, "%s: '%s' overlaps '%s' at y=%d/%d\n",
                        capture, label, other->figure ? other->figure : other->label,
                        text->top, other->top);
                exit(1);
            }
        }
    }
    assert(dots == (unsigned)(active_center >= 0));
}

static void check_rosary_highlight(unsigned position)
{
    const unsigned closing = MISSA_ROSARY_INTRO + 5 * MISSA_ROSARY_DECADE_FATIMA;
    int x = 120, y = 101;
    int loop_radius = 0;
    if (position >= MISSA_ROSARY_INTRO && position < closing) {
        unsigned index = position - MISSA_ROSARY_INTRO;
        unsigned step = index % MISSA_ROSARY_DECADE_FATIMA;
        unsigned bead = step < 2 ? 0 : step < 12 ? step - 1 : 10;
        unsigned station = index / MISSA_ROSARY_DECADE_FATIMA * 11 + bead;
        x = church_beads[station][0];
        y = church_beads[station][1];
        loop_radius = bead ? 3 : 4;
    } else if (position < 2 || position == closing + 2) {
        y = 130;
    } else if (position < 6) {
        y = 108 + 5 * (5 - (int)position);
    }
    y += LCD_SIZE - CANVAS_ROWS;

    const struct layout_box *rosary = &layout->boxes[layout->count - 1];
    assert(rosary->figure && strcmp(rosary->figure, "rosary") == 0);
    int last_gold_row = -1;
    for (int row = rosary->top; row < rosary->bottom; ++row) {
        for (int col = rosary->left; col < rosary->right; ++col) {
            if (screen[row][col] != CHURCH_LIGHT) continue;
            assert(abs(col - x) <= 5 && abs(row - y) <= 6);
            last_gold_row = row;
        }
    }
    assert(last_gold_row >= 0);
    if (loop_radius) {
        assert(last_gold_row == y + loop_radius);
        assert(screen[last_gold_row][x] == CHURCH_LIGHT);
    }
}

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
    check_layout(name);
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

static void expect_date(int year, int month, int day)
{
    assert(settings.year == year && settings.month == month && settings.day == day);
}

static void test_date(void)
{
    now_ms = UINT32_MAX - 2000;
    app_init();
    app_ui_init();
    expect_date(2026, 11, 2);
    assert(choosing_date);
    tap(B_OCTUP);
    tap(B_OCTDN);
    expect_date(2026, 11, 2);
    tap(B_HOME);
    turn(EN_K1, 100);
    expect_date(2026, 11, 30);
    turn(EN_K2, -100);
    turn(EN_K1, 100);
    expect_date(2026, 1, 31);
    turn(EN_K2, 1);
    expect_date(2026, 2, 28);
    turn(EN_K3, -26);
    turn(EN_K1, 100);
    expect_date(2000, 2, 29);
    turn(EN_K3, -1000);
    expect_date(1900, 2, 28);
    turn(EN_K1, 100);
    expect_date(1900, 2, 28);
    turn(EN_K2, -100);
    turn(EN_K1, -100);
    turn(EN_K1, -1);
    expect_date(1900, 1, 1);
    turn(EN_K3, 1000);
    turn(EN_K2, 100);
    turn(EN_K1, 100);
    turn(EN_K1, 1);
    expect_date(2199, 12, 31);
    assert(choosing_date && store_writes == 0);

    turn(EN_K3, -199);
    tap(B_PLAY);
    assert(!choosing_date && settings.mode == 0 && store_writes == 1);
    expect_date(2000, 12, 31);
    tap(B_OCTUP);
    tap(B_OCTDN);
    expect_date(2000, 12, 31);
    assert(store_writes == 1 && !date_pending);
    turn(EN_K1, -1);
    expect_date(2000, 12, 30);
    turn(EN_K1, 2);
    expect_date(2001, 1, 1);
    turn(EN_K1, -1);
    turn(EN_K1, 1);
    tap(B_FX);
    now_ms += 2999;
    app_frame();
    assert(store_writes == 1);
    tap(B_SEL);
    turn(EN_SELECT, 30);
    expect_date(2001, 1, 31);
    now_ms += 2999;
    app_frame();
    assert(store_writes == 1);
    ++now_ms;
    fail_save = 1;
    app_frame();
    assert(store_writes == 1 && date_pending);
    fail_save = 0;
    now_ms += 2999;
    app_frame();
    assert(store_writes == 1);
    ++now_ms;
    app_frame();
    assert(store_writes == 2 && !date_pending);
    app_init();
    expect_date(2001, 1, 31);
    assert(choosing_date && settings.tone == 0 && settings.mode == 0);

    now_ms = UINT32_MAX - 1000;
    tap(B_SEL);
    assert(!choosing_date && settings.mode == 0 && store_writes == 3);
    now_ms += DAY_MS - 1;
    app_frame();
    expect_date(2001, 1, 31);
    assert(store_writes == 3);
    ++now_ms;
    app_frame();
    expect_date(2001, 2, 1);
    assert(store_writes == 4 && !date_pending);
    now_ms += 2 * DAY_MS + 14;
    app_frame();
    expect_date(2001, 2, 3);
    assert(store_writes == 5);
    tap(B_FX);
    turn(EN_K1, 1);
    tap(B_SAVE);
    assert(store_writes == 6 && !date_pending);
    app_init();
    expect_date(2001, 2, 4);
    assert(settings.tone == 1 && choosing_date);

    missa_settings_t legacy = {.magic=MISSA_MAGIC, .year=2024, .month=2, .day=29,
                               .mode=3, .rosary_pos=7, .tone=2, .mystery=255};
    memcpy(store, &legacy, 12);
    stored = 12;
    app_init();
    expect_date(2024, 2, 29);
    assert(settings.mode == 3 && settings.rosary_pos == 7 && settings.tone == 2);
    assert(settings.tempo == 100 && settings.mystery == 0);
    tap(B_PLAY);
    assert(settings.mode == 0 && stored == sizeof settings);
    now_ms += DAY_MS;
    app_frame();
    expect_date(2024, 3, 1);
    app_init();
    expect_date(2024, 3, 1);
    assert(settings.mode == 3 && settings.tone == 2);
    legacy.year = 1900;
    memcpy(store, &legacy, 12);
    stored = 12;
    app_init();
    expect_date(2026, 11, 2);
    unsigned writes = store_writes;
    turn(EN_K1, 1);
    now_ms += DATE_SAVE_MS - 1;
    app_frame();
    assert(store_writes == writes);
    ++now_ms;
    app_frame();
    assert(choosing_date && store_writes == writes + 1);
    app_init();
    expect_date(2026, 11, 3);
    puts("Today controls, flash storage, debounce and rollover passed");
}

int main(int argc, char **argv)
{
    if (argc != 2) return 1;
    const char *dir = argv[1];
    if (strcmp(dir, "--test-date") == 0) {
        test_date();
        return 0;
    }
    app_init();
    app_ui_init();
    app_frame();
    shot(dir, "today");
    turn(EN_K2, 1);
    turn(EN_K1, 23);
    shot(dir, "today-christmas");
    turn(EN_K2, -1);
    turn(EN_K1, -23);
    tap(B_PLAY);
    shot(dir, "missa");
    unsigned before = blits;
    app_frame();
    assert(blits == before);
    tap(B_SEL);
    tap(B_EDIT);
    shot(dir, "calendarium-black");
    turn(EN_SELECT, 1);
    assert(strcmp(day_observance.name, "Saint Martin de Porres") == 0);
    assert(strcmp(day_observance.rank, "Optional Memorial") == 0);
    shot(dir, "calendarium");
    turn(EN_SELECT, 40);
    shot(dir, "calendarium-rose");
    turn(EN_SELECT, 12);
    shot(dir, "calendarium-white");
    turn(EN_SELECT, 91);
    shot(dir, "calendarium-red");
    turn(EN_SELECT, -1);
    assert(settings.day == 25);
    tap(B_SEL);
    shot(dir, "cantus-stopped");
    tap(B_PLAY);
    audio(20);
    shot(dir, "cantus-playing");
    before = blits;
    audio(8);
    shot(dir, "cantus-caption-arc");
    audio(26);
    assert(blits > before);
    shot(dir, "cantus-next-note");
    tap(B_PLAY);
    shot(dir, "cantus-paused");
    before = blits;
    audio(60);
    assert(blits == before);
    unsigned old_cursor = audible_cursor;
    tap(B_SEQ);
    audio(1);
    assert(player.paused && audible_cursor > old_cursor);
    tap(B_PLAY);
    audio(6350);
    assert(!player.playing);
    shot(dir, "cantus-complete");
    turn(EN_K1, 1);
    shot(dir, "cantus-hymn");
    tap(B_PLAY);
    audio(140);
    shot(dir, "cantus-hymn-playing");
    tap(B_REC);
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
    turn(EN_SELECT, 1);
    tap(B_GLO);
    shot(dir, "rosarium-prayer-text");
    turn(EN_SELECT, 1);
    shot(dir, "rosarium-prayer-next-page");
    tap(B_PLAY);
    audio(270);
    shot(dir, "rosarium-creed-listening");
    tap(B_GLO);
    turn(EN_SELECT, 1);
    shot(dir, "rosarium-our-father");
    tap(B_GLO);
    shot(dir, "rosarium-our-father-text");
    tap(B_GLO);
    tap(B_PLAY);
    audio(270);
    assert(speech.elapsed > 60000);
    shot(dir, "rosarium-listening");
    tap(B_PLAY);
    audio(50);
    assert(settings.rosary_pos == 3 && speech.elapsed < 13000);
    audio(240);
    uint32_t last_bead_clock = speech.elapsed;
    tap(B_PLAY);
    audio(50);
    assert(settings.rosary_pos == 4 && speech.elapsed < last_bead_clock);
    tap(B_GLO);
    turn(EN_SELECT, 14);
    while (mystery_set != 1) tap(B_EDIT);
    shot(dir, "rosarium-decade");
    tap(B_EDIT);
    turn(EN_SELECT, 14);
    shot(dir, "rosarium-sorrowful");
    tap(B_EDIT);
    turn(EN_SELECT, 100);
    shot(dir, "rosarium-closing");
    tap(B_SEQ);
    shot(dir, "rosarium-concluding-prayer");
    tap(B_SAVE);
    unsigned saved_position = settings.rosary_pos, saved_mystery = settings.mystery;
    settings.rosary_pos = settings.mystery = settings.day = 0;
    player.tempo = 0;
    app_init();
    assert(settings.rosary_pos == saved_position && settings.mystery == saved_mystery);
    assert(settings.day == 25 && score_selection == 2 && player.tempo == 85);
    app_ui_init();
    app_frame();

    choosing_date = false;
    settings.year = 2026;
    settings.month = 11;
    settings.day = 3;
    date_changed(plat_ms());
    tap(B_SEL);
    assert(settings.mode == MODE_LECTIO && !lectio_gospel);
    shot(dir, "lectio-weekday");
    tap(B_PLAY);
    assert(!lectio_gospel);
    turn(EN_K2, 1);
    assert(calendar_choice == 1 && lectio_reading(0));
    turn(EN_K1, 26);
    assert(settings.day == 29 && calendar_choice == 0);
    shot(dir, "lectio-sunday");
    tap(B_PLAY);
    assert(lectio_gospel && lectio_page == 0 && lectio_last_page > 1);
    shot(dir, "lectio-gospel-first");
    tap(B_SEL);
    assert(lectio_page == 1 && settings.day == 29 && settings.mode == MODE_LECTIO);
    turn(EN_SELECT, 100);
    assert(lectio_page == lectio_last_page);
    shot(dir, "lectio-gospel-last");
    tap(B_PLAY);
    assert(!lectio_gospel && lectio_page == 0);

    settings.month = 5;
    settings.day = 1;
    date_changed(plat_ms());
    app_frame();
    assert(lectio_reading(1) && lectio_reading(0) != lectio_reading(1));
    tap(B_EDIT);
    assert(lectio_variant == 1);
    tap(B_EDIT);
    assert(lectio_variant == 0);

    settings.mode = MODE_LECTIO;
    unsigned reading_pages = 0, gospel_pages = 0;
    choosing_date = false;
    for (int year = 2026; year <= 2030; ++year)
        for (int month = 1; month <= 12; ++month)
            for (int day = 1; day <= missa_days_in_month(year, month); ++day) {
                settings.year = year;
                settings.month = month;
                settings.day = day;
                unsigned choices = missa_calendar_choices(year, month, day);
                for (unsigned choice = 0; choice < choices; ++choice) {
                    day_observance = missa_calendar_choice(year, month, day, choice, false);
                    church_board();
                    check_layout("calendar title sweep");
                    choosing_date = true;
                    church_board();
                    church_body(0, 0);
                    check_layout("Today title sweep");
                    choosing_date = false;
                    calendar_choice = choice;
                    assert(lectio_reading(0));
                    for (lectio_variant = 0; lectio_variant < 3; ++lectio_variant) {
                        if (!lectio_reading(lectio_variant)) continue;
                        for (lectio_page = 0; ; ++lectio_page) {
                            church_board();
                            church_body(0, 0);
                            check_layout("Lectio references sweep");
                            ++reading_pages;
                            if (lectio_page == lectio_last_page) break;
                        }
                    }
                    lectio_variant = 0;
                }
            }
    church_board();
    for (lectio_gospel = 1; lectio_gospel < MISSA_COUNT(missa_gospels); ++lectio_gospel) {
        missa_gospel_decode(lectio_gospel, lectio_text);
        assert(strlen(lectio_text) == missa_gospels[lectio_gospel].length);
        for (lectio_page = 0; ; ++lectio_page) {
            church_body(0, 0);
            check_layout("Lectio Gospel sweep");
            ++gospel_pages;
            if (lectio_page == lectio_last_page) break;
        }
    }
    printf("Lectio: %u references pages and %u Gospel pages checked\n", reading_pages, gospel_pages);
    lectio_reset();
    settings.mode = 3;
    unsigned heard = 0;
    for (mystery_set = 0; mystery_set < 4; ++mystery_set)
        for (settings.rosary_pos = 0; settings.rosary_pos < missa_rosary_length(1); ++settings.rosary_pos) {
            prayer_text = false;
            church_body(0, 0);
            check_layout("rosary mystery sweep");
            check_rosary_highlight(settings.rosary_pos);
            prayer_text = true;
            for (unsigned page = 0; page < 9; ++page) {
                prayer_page = page;
                church_body(0, 0);
                check_layout("prayer text sweep");
            }
            bead_started = true;
            unsigned index = prayer_recording(settings.rosary_pos);
            const missa_recording *clip = &missa_recordings[index];
            if (clip->frames && !(heard & (1u << index))) {
                heard |= 1u << index;
                unsigned last = clip->words[clip->count - 1].end / 20 + 1;
                for (shown_speech_clock = 0; shown_speech_clock <= last; ++shown_speech_clock) {
                    church_body(0, 0);
                    check_layout("spoken prayer and arc sweep");
                }
            }
            bead_started = false;
        }
    assert(heard == 0x1fe);
    settings.mode = 2;
    for (score_selection = 0; score_selection < SCORE_COUNT; ++score_selection)
        for (player.part_mode = 0; player.part_mode < part_count(score_selection); ++player.part_mode)
            for (unsigned cursor = 0; cursor <= missa_scores[score_selection].count; ++cursor) {
                shown_score_tick = cursor ? missa_scores[score_selection].events[cursor - 1].tick : 0;
                church_body(cursor, 1);
                check_layout(missa_scores[score_selection].title);
                shown_score_tick += 12;
                church_body(cursor, 1);
                check_layout("Cantus arc sweep");
            }
    for (score_selection = 0; score_selection < SCORE_COUNT; ++score_selection) {
        unsigned count;
        const missa_caption *words = score_words(&count);
        player.part_mode = 0;
        unsigned cursor = 0;
        for (unsigned i = 0; i < count; ++i) {
            unsigned start = words[i].start > 33 ? words[i].start - 33 : 0;
            if (i && start < words[i - 1].start) start = words[i - 1].start;
            for (shown_score_tick = start; shown_score_tick <= words[i].start; ++shown_score_tick) {
                while (cursor < missa_scores[score_selection].count &&
                       missa_scores[score_selection].events[cursor].tick <= shown_score_tick)
                    ++cursor;
                church_body(cursor, 1);
                check_layout(missa_scores[score_selection].title);
                if (shown_score_tick == words[i].start) {
                    const struct layout_strip *body = &strips[1];
                    for (unsigned j = 0; j < body->count; ++j) {
                        const struct layout_box *box = &body->boxes[j];
                        if (box->figure && !strcmp(box->figure, "word dot"))
                            assert(box->left + 2 == active_center && box->top + 2 == active_caption_y);
                    }
                }
            }
        }
    }
    assert(cuts == 0);
    printf("Preview: capture and date/prayer/score sweeps passed layout checks; 0 canvas cuts; transport and save checks passed\n");
    return 0;
}
