/* SPDX-License-Identifier: MIT
 * MISSA church interior, drawn in two strips on the fm1-base canvas.
 * Included in the app's unity translation unit for access to cv_*.
 */
#pragma once

#define CHURCH_NAVE RGB(24, 19, 16)
#define CHURCH_WALL RGB(35, 36, 40)
#define CHURCH_STONE RGB(108, 100, 87)
#define CHURCH_EDGE RGB(155, 140, 111)
#define CHURCH_SHADOW RGB(65, 61, 58)
#define CHURCH_INK RGB(246, 235, 210)
#define CHURCH_MUTED RGB(187, 177, 158)
#define CHURCH_BRASS RGB(209, 176, 111)
#define CHURCH_LIGHT RGB(255, 214, 126)

#ifndef CHURCH_FIGURE
#define CHURCH_FIGURE(name) ((void)0)
#endif

enum { CHURCH_BOARD_ROWS = 96, CHURCH_BODY_ROWS = 144 };

static const struct {
    const char *name;
    uint16_t shade, cloth, glass;
} church_colors[MISSA_COLOR_COUNT] = {
    {"Violet", RGB(48,31,63), RGB(104,68,133), RGB(165,115,199)},
    {"White", RGB(125,121,106), RGB(228,220,196), RGB(255,247,221)},
    {"Red", RGB(72,24,29), RGB(150,45,52), RGB(222,96,88)},
    {"Green", RGB(22,51,39), RGB(48,109,79), RGB(114,182,124)},
    {"Rose", RGB(78,40,57), RGB(169,86,114), RGB(232,144,164)},
    {"Black", RGB(14,14,16), RGB(40,39,42), RGB(118,112,125)},
};

static void church_disc(int x, int y, int radius, uint16_t color)
{
    for (int dy = -radius; dy <= radius; ++dy) {
        int dx = radius;
        while (dx * dx + dy * dy > radius * radius) --dx;
        cv_rect(x - dx, y + dy, 2 * dx + 1, 1, color);
    }
}

static void church_line(int x, int y, int to_x, int to_y, uint16_t color)
{
    int dx = to_x - x, dy = to_y - y;
    int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    int length = ax > ay ? ax : ay;
    if (!length) {
        cv_rect(x, y, 1, 1, color);
        return;
    }
    for (int i = 0; i <= length; ++i)
        cv_rect(x + dx * i / length, y + dy * i / length, 1, 1, color);
}

static int church_width(const felucca_font_t *font, const char *label)
{
    int width = 0;
    for (; *label; ++label) width += font->adv[(unsigned char)*label - font->first];
    return width;
}

static void church_center(int y, const felucca_font_t *font, const char *label, uint16_t color)
{
    cv_text((240 - church_width(font, label)) / 2, y, font, label, color);
}

/* Left edge of the opening, on continuous screen coordinates. */
static int church_inner_edge(int y)
{
    int t = y - 4;
    if (t <= 0) return 120;
    int span = t < 66 ? 113 * t * (132 - t) / (66 * 66) : 113;
    return span > 12 ? 131 - span : 120;
}

static uint16_t church_interior(int x, int y)
{
    int dx = x - 120;
    int light = 12 - y / 20 - (dx < 0 ? -dx : dx) / 13;
    if (light < 0) light = 0;
    uint16_t glass = church_colors[day_observance.color].glass;
    return RGB(24 + light * (glass >> 11) / 22,
               19 + light * ((glass >> 5) & 63) / 44,
               16 + light * (glass & 31) / 22);
}

static char *church_append(char *dst, const char *src)
{
    while (*src) *dst++ = *src++;
    *dst = 0;
    return dst;
}

static void church_digits(char *text, unsigned length, unsigned value)
{
    while (length) {
        text[--length] = (char)('0' + value % 10);
        value /= 10;
    }
}

static void church_masonry(int offset, int rows)
{
    for (int row = 0; row < rows; ++row) {
        int y = row + offset, inner = church_inner_edge(y);
        if (y < 4) continue;
        int outer = inner > 12 ? inner - 12 : 6;
        if (y < 9) outer = church_inner_edge(y + 4) - 3;

        for (int side = 0; side < 2; ++side) {
            int x = side ? 240 - inner : outer;
            int w = inner - outer;
            for (int column = 0; column < w; ++column) {
                int depth = side ? w - 1 - column : column;
                int course = y < 70 ? y + (70 - y) * depth / 110 : y;
                bool joint = y < 70 ? course % 9 == 4 : (course - 70) % 17 == 0;
                uint16_t face = depth == 1 ? CHURCH_EDGE : CHURCH_STONE;
                if (joint || depth >= w - 2) face = CHURCH_SHADOW;
                cv_rect(x + column, row, 1, 1, face);
            }
        }
        for (int x = inner; x < 120; x += 4) {
            int w = x + 4 > 120 ? 120 - x : 4;
            uint16_t color = church_interior(x, y);
            cv_rect(x, row, w, 1, color);
            cv_rect(240 - x - w, row, w, 1, color);
        }
    }
}

static void church_rose(void)
{
    static const int8_t lobes[8][2] = {
        {0,-14}, {10,-10}, {14,0}, {10,10}, {0,14}, {-10,10}, {-14,0}, {-10,-10}
    };
    missa_color c = day_observance.color;
    CHURCH_FIGURE("rose window");
    church_disc(120, 34, 23, CHURCH_SHADOW);
    church_disc(120, 34, 22, CHURCH_EDGE);
    church_disc(120, 34, 20, CHURCH_NAVE);
    church_disc(120, 34, 19, church_colors[c].shade);
    for (unsigned i = 0; i < 8; ++i) {
        int dx = lobes[i][0], dy = lobes[i][1];
        int x = 120 + dx, y = 34 + dy;
        church_line(120, 34, 120 + dx * 4 / 3, 34 + dy * 4 / 3, CHURCH_NAVE);
        for (int radius = 6; radius < 14; ++radius)
            church_disc(120 + dx * radius / 14, 34 + dy * radius / 14,
                        1 + (radius - 6) / 2, CHURCH_NAVE);
        for (int radius = 7; radius < 14; ++radius)
            church_disc(120 + dx * radius / 14, 34 + dy * radius / 14,
                        (radius - 6) / 2, church_colors[c].cloth);
        church_disc(x, y, 6, CHURCH_NAVE);
        church_disc(x, y, 5, i % 2 ? church_colors[c].cloth : church_colors[c].glass);
        church_line(x - dy / 4, y + dx / 4, x + dy / 4, y - dx / 4, CHURCH_SHADOW);
    }
    church_disc(120, 34, 7, CHURCH_NAVE);
    church_disc(120, 34, 5, church_colors[c].glass);
    church_disc(120, 34, 2, church_colors[c].cloth);
    CHURCH_FIGURE(NULL);
}

static void church_day_name(void)
{
    const char *name = day_observance.name;
    if (church_width(&FONT_B, name) <= 190) {
        church_center(72, &FONT_B, name, CHURCH_INK);
        return;
    }
    const felucca_font_t *font = &FONT_XS;
    const char *wrap = name;
    int width = 0, half = church_width(font, name) / 2, best = 1000;
    for (const char *p = name; *p; ++p) {
        int distance = width > half ? width - half : half - width;
        if (*p == ' ' && distance < best) {
            best = distance;
            wrap = p;
        }
        width += font->adv[(unsigned char)*p - font->first];
    }
    char first[96];
    size_t len = (size_t)(wrap - name);
    memcpy(first, name, len);
    first[len] = 0;
    church_center(68, font, first, CHURCH_INK);
    church_center(80, font, wrap + 1, CHURCH_INK);
}

static void church_board(void)
{
    static const char *const months[] = {"Jan","Feb","Mar","Apr","May","Jun",
                                         "Jul","Aug","Sep","Oct","Nov","Dec"};
    char date[] = "00 XXX 0000";
    church_digits(date, 2, settings.day);
    memcpy(date + 3, months[settings.month - 1], 3);
    church_digits(date + 7, 4, settings.year);
    cv_begin(240, CHURCH_BOARD_ROWS, CHURCH_WALL);
    church_masonry(0, CHURCH_BOARD_ROWS);
    church_rose();
    church_center(55, &FONT_XS, date, CHURCH_BRASS);
    church_day_name();
    cv_blit(0, 0);
}

static void church_rule(int y)
{
    cv_rect(35, y, 170, 1, CHURCH_SHADOW);
}

static void church_cross(int x, int y, int scale, uint16_t color)
{
    cv_rect(x - scale / 2, y, scale, 9 * scale, color);
    cv_rect(x - 3 * scale, y + 2 * scale, 7 * scale, scale, color);
    /* Corpus, with a bowed head and arms along the crossbar. */
    church_disc(x, y + 2 * scale, scale, CHURCH_INK);
    church_line(x - 2 * scale, y + 2 * scale, x, y + 3 * scale, CHURCH_INK);
    church_line(x + 2 * scale, y + 2 * scale, x, y + 3 * scale, CHURCH_INK);
    cv_rect(x, y + 3 * scale, 1, 4 * scale, CHURCH_INK);
}

static void church_candle(int x)
{
    cv_rect(x - 4, 72, 9, 2, CHURCH_BRASS);
    cv_rect(x, 67, 1, 5, CHURCH_BRASS);
    cv_rect(x - 1, 55, 3, 12, CHURCH_INK);
    cv_rect(x, 52, 1, 2, CHURCH_STONE);
    church_disc(x, 50, 1, CHURCH_LIGHT);
    cv_rect(x, 47, 1, 2, CHURCH_LIGHT);
}

static void church_frontal(int x, int y, int w, int h)
{
    missa_color c = day_observance.color;
    cv_rect(x, y, w, h, church_colors[c].shade);
    cv_rect(x + 3, y, w - 6, h - 2, church_colors[c].cloth);
    cv_rect(x + 5, y, 1, h - 2, CHURCH_BRASS);
    cv_rect(x + w - 6, y, 1, h - 2, CHURCH_BRASS);
    cv_rect(x + 5, y + h - 6, w - 10, 1, CHURCH_BRASS);
}

static void church_altar(void)
{
    CHURCH_FIGURE("altar");
    church_cross(120, 34, 3, CHURCH_BRASS);
    church_candle(77);
    church_candle(163);
    cv_rect(55, 106, 130, 3, CHURCH_SHADOW);
    cv_rect(64, 102, 112, 4, CHURCH_STONE);
    church_frontal(71, 77, 98, 25);
    cv_rect(64, 74, 112, 3, CHURCH_INK);
    CHURCH_FIGURE(NULL);
    church_center(114, &FONT_B, day_observance.rank, CHURCH_INK);
}

static void church_calendar_body(void)
{
    const char *color = church_colors[day_observance.color].name;
    char sunday[] = "Sunday cycle  A";
    char weekday[] = "Weekday cycle  II";
    sunday[14] = day_observance.sunday_cycle;
    weekday[16] = day_observance.weekday_cycle[1];

    church_center(29, &FONT_B, day_observance.season, CHURCH_INK);
    CHURCH_FIGURE("vestment colour");
    church_frontal(99, 51, 42, 20);
    CHURCH_FIGURE(NULL);
    church_center(73, &FONT_XS, color, CHURCH_MUTED);
    church_rule(87);
    cv_text(35, 91, &FONT_XS, sunday, CHURCH_INK);
    cv_text(123, 91, &FONT_XS, weekday, CHURCH_INK);
    church_center(106, &FONT_XS, day_observance.rank, CHURCH_INK);
    church_center(122, &FONT_XS, "OCT- / OCT+", CHURCH_MUTED);
}

static int church_pitch_y(unsigned note, unsigned part, int middle)
{
    static const uint8_t steps[] = {0,0,1,1,2,3,3,4,4,5,5,6};
    static const int hymn_centers[] = {41,37,33,28};
    int step = (int)(note / 12) * 7 + steps[note % 12];
    return middle - (step - (score_selection == 1 ? hymn_centers[part] : 36));
}

static void church_note(const missa_event *event, int x, int middle, bool sounding)
{
    int y = church_pitch_y(event->note, event->part, middle);
    int first_line = middle - 4;
    for (int ledger = first_line - 2; ledger >= y; ledger -= 2)
        cv_rect(x - 4, ledger, 9, 1, CHURCH_STONE);
    for (int ledger = middle + 6; ledger <= y; ledger += 2)
        cv_rect(x - 4, ledger, 9, 1, CHURCH_STONE);
    uint16_t ink = sounding ? CHURCH_LIGHT : CHURCH_INK;
    if (event->note % 12 == 10) {
        cv_rect(x - 7, y - 3, 1, 5, ink);
        cv_rect(x - 6, y - 1, 2, 2, ink);
    }
    cv_rect(x - 2, y - 1, 5, 3, ink);
}

static void church_staff(unsigned cursor, unsigned status)
{
    const missa_event *events = missa_scores[score_selection].events;
    unsigned count = missa_scores[score_selection].count;
    if (cursor > count || !status) cursor = 0;
    const unsigned columns = 8;
    unsigned current = 0, group = 0;
    int last_tick = -1;
    for (unsigned i = 0; i < cursor; ++i) {
        const missa_event *event = &events[i];
        if (!event->on || event->tick == last_tick ||
            (player.part_mode && event->part + 1u != player.part_mode)) continue;
        if (group++ % columns == 0) current = i;
        last_tick = event->tick;
    }
    bool satb = score_selection == 1 && !player.part_mode;
    for (unsigned lane = 0; lane < (satb ? 4u : 1u); ++lane) {
        int middle = satb ? 44 + 19 * (int)lane : 79;
        CHURCH_FIGURE("staff");
        for (int y = middle - 4; y <= middle + 4; y += 2)
            cv_rect(47, y, 155, 1, CHURCH_STONE);
        cv_rect(201, middle - 4, 1, 9, CHURCH_STONE);
        CHURCH_FIGURE(NULL);
    }
    CHURCH_FIGURE("notes");
    /* Every bundled score is monophonic within each part. Find the
     * latest event for each part, including notes tied across a page. */
    unsigned active[4] = {count, count, count, count};
    unsigned seen = 0;
    for (unsigned i = cursor; i && seen != 15; ) {
        const missa_event *event = &events[--i];
        unsigned part = event->part;
        if (seen & (1u << part)) continue;
        seen |= 1u << part;
        if (event->on && (!player.part_mode || part + 1u == player.part_mode))
            active[part] = i;
    }
    bool carry = false;
    for (unsigned part = 0; part < 4; ++part)
        if (active[part] < current) {
            church_note(&events[active[part]], 55, satb ? 44 + 19 * (int)part : 79, true);
            carry = true;
        }

    unsigned column = 0;
    int tick = -1;
    for (unsigned i = current; i < count; ++i) {
        const missa_event *event = &events[i];
        if (!event->on || (player.part_mode && event->part + 1u != player.part_mode)) continue;
        if (event->tick != tick) {
            if (tick >= 0 && ++column == columns) break;
            tick = event->tick;
        }
        int x = 55 + (int)column * 19;
        if (carry) x = 68 + (int)column * 18;
        church_note(event, x, satb ? 44 + 19 * event->part : 79, i == active[event->part]);
    }
    CHURCH_FIGURE(NULL);
}

static void church_cantus(unsigned cursor, unsigned status)
{
    static const char *const parts[] = {"All parts","Soprano","Alto","Tenor","Bass"};
    static const char *const tones[] = {"Organ","Choir","Bell"};
    static const char *const transport[] = {"Stopped","Playing","Paused"};
    bool satb = score_selection == 1 && !player.part_mode;
    char line[48];
    char bpm[] = "000 bpm / ";
    church_digits(bpm, 3, player.tempo);
    char *end = church_append(line, transport[status]);
    end = church_append(end, " / ");
    end = church_append(end, bpm + (bpm[0] == '0'));
    church_append(end, tones[settings.tone]);
    church_center(21, &FONT_B, missa_scores[score_selection].title, CHURCH_INK);
    if (satb) {
        for (unsigned lane = 0; lane < 4; ++lane) {
            char initial[] = {parts[lane + 1][0], 0};
            cv_text(32, 38 + 19 * (int)lane, &FONT_XS, initial, CHURCH_MUTED);
        }
    } else {
        church_center(46, &FONT_XS, score_selection == 1 ? parts[player.part_mode] :
                      missa_scores[score_selection].source, CHURCH_MUTED);
    }
    church_staff(cursor, status);
    church_center(121, &FONT_XS, line, status == 1 ? CHURCH_LIGHT : CHURCH_MUTED);
}

/* The five decades are spaced apart at the five larger Our Father beads. */
static const uint8_t church_beads[55][2] = {
    {107,104}, {97,103}, {92,103}, {86,102}, {81,102}, {76,101}, {71,100}, {65,99}, {60,98}, {55,97}, {50,95},
    {41,91}, {36,83}, {40,79}, {45,77}, {50,75}, {55,73}, {60,72}, {65,71}, {71,70}, {76,69}, {81,68},
    {91,67}, {101,66}, {106,66}, {112,66}, {117,66}, {123,66}, {128,66}, {134,66}, {138,66}, {144,67}, {150,67},
    {160,68}, {169,70}, {174,71}, {180,72}, {185,73}, {190,75}, {195,76}, {200,79}, {203,83}, {203,88}, {199,91},
    {190,96}, {180,98}, {175,99}, {169,100}, {164,101}, {159,102}, {154,102}, {148,103}, {143,103}, {137,104}, {133,104},
};

static void church_rosary(void)
{
    static const char *const mysteries[] = {"Joyful Mysteries","Luminous Mysteries",
                                           "Sorrowful Mysteries","Glorious Mysteries"};
    unsigned position = settings.rosary_pos;
    unsigned decade = missa_rosary_decade(position, 1);
    unsigned bead = missa_rosary_bead(position, 1);
    unsigned active = 55;
    const unsigned closing = MISSA_ROSARY_INTRO + 5 * MISSA_ROSARY_DECADE_FATIMA;
    bool in_decade = position >= MISSA_ROSARY_INTRO && position < closing;
    if (in_decade) {
        unsigned step = (position - MISSA_ROSARY_INTRO) % MISSA_ROSARY_DECADE_FATIMA;
        active = (decade - 1) * 11 + (step < 2 ? 0 : bead ? bead : 10);
    }
    church_center(20, &FONT_B, mysteries[mystery_set], CHURCH_INK);
    if (in_decade) {
        char mystery[48] = "0. ";
        church_digits(mystery, 1, decade);
        church_append(mystery + 3, missa_mystery_name(mystery_set, decade));
        church_center(35, &FONT_XS, mystery, CHURCH_MUTED);
    }
    church_center(49, &FONT_XS, missa_rosary_prayer(position, 1), CHURCH_INK);

    CHURCH_FIGURE("rosary");
    for (unsigned i = 0; i < 54; ++i)
        church_line(church_beads[i][0], church_beads[i][1],
                    church_beads[i + 1][0], church_beads[i + 1][1], CHURCH_STONE);
    church_line(120, 106, church_beads[0][0], church_beads[0][1], CHURCH_STONE);
    church_line(120, 106, church_beads[54][0], church_beads[54][1], CHURCH_STONE);
    for (unsigned i = 0; i < 55; ++i) {
        int x = church_beads[i][0], y = church_beads[i][1];
        if (i == active) church_disc(x, y, 4, CHURCH_SHADOW);
        church_disc(x, y, i % 11 == 0 || i == active ? 3 : 2,
                    i == active ? CHURCH_LIGHT : CHURCH_BRASS);
        if (i == active) church_disc(x, y, 1, CHURCH_INK);
    }

    bool at_center = position == 6 || position == closing || position == closing + 1;
    church_disc(120, 106, 4, CHURCH_BRASS);
    church_disc(120, 106, 2, at_center ? CHURCH_LIGHT : CHURCH_SHADOW);
    cv_rect(120, 110, 1, 20, CHURCH_STONE);
    for (unsigned i = 0; i < 4; ++i) {
        bool lit = position == 5 - i;
        church_disc(120, 112 + 4 * (int)i, i == 3 || lit ? 2 : 1,
                    lit ? CHURCH_LIGHT : CHURCH_BRASS);
    }
    bool at_cross = position < 2 || position == closing + 2;
    if (at_cross) church_disc(120, 134, 7, CHURCH_SHADOW);
    church_cross(120, 130, 1, at_cross ? CHURCH_LIGHT : CHURCH_STONE);
    CHURCH_FIGURE(NULL);
}

#include "prayer_texts.h"

static void church_prayer_text(void)
{
    const char *name = missa_rosary_prayer(settings.rosary_pos, 1);
    if (settings.rosary_pos >= 3 && settings.rosary_pos <= 5) name = "HAIL MARY";
    church_center(20, &FONT_B, name, CHURCH_INK);
    const char *text = NULL;
    for (unsigned i = 0; i < sizeof missa_prayers / sizeof *missa_prayers; ++i) {
        const char *left = name, *right = missa_prayers[i].name;
        while (*left && *left == *right) { ++left; ++right; }
        if (*left == *right) {
            text = missa_prayers[i].text;
            break;
        }
    }
    if (!text) {
        church_center(51, &FONT_XS,
                      missa_mystery_name(mystery_set, missa_rosary_decade(settings.rosary_pos, 1)),
                      CHURCH_MUTED);
        prayer_page = 0;
        return;
    }

    enum { ROWS = 6 };
    char rows[ROWS][64];
    unsigned page = 0, row = 0;
    while (*text) {
        if (row == ROWS) {
            if (page == prayer_page) break;
            ++page;
            row = 0;
        }
        unsigned len = 0, split = 0;
        int width = 0;
        while (text[len] && len + 1 < sizeof rows[0]) {
            if (text[len] == ' ') split = len;
            width += FONT_XS.adv[(unsigned char)text[len] - FONT_XS.first];
            if (width > 181) break;
            ++len;
        }
        if (text[len] && split) len = split;
        memcpy(rows[row], text, len);
        rows[row++][len] = 0;
        text += len;
        if (*text == ' ') ++text;
    }
    prayer_page = (uint8_t)page;
    for (unsigned i = 0; i < row; ++i)
        church_center(37 + 13 * (int)i, &FONT_XS, rows[i], CHURCH_INK);
    if (page || *text) {
        char number[] = "Page 0";
        church_digits(number + 5, 1, page + 1);
        church_center(122, &FONT_XS, number, CHURCH_MUTED);
    }
}

static void church_body(unsigned cursor, unsigned status)
{
    static const char *const modes[] = {"Missa", "Calendarium", "Cantus", "Rosarium"};
    cv_begin(240, CHURCH_BODY_ROWS, CHURCH_WALL);
    church_masonry(CHURCH_BOARD_ROWS, CHURCH_BODY_ROWS);
    church_rule(0);
    church_center(3, &FONT_B, modes[settings.mode], CHURCH_BRASS);
    switch (settings.mode) {
    case 0: church_altar(); break;
    case 1: church_calendar_body(); break;
    case 2: church_cantus(cursor, status); break;
    case 3:
        if (prayer_text) church_prayer_text();
        else church_rosary();
        break;
    }
    cv_blit(0, CHURCH_BOARD_ROWS);
}
