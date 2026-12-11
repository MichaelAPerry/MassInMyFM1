/* SPDX-License-Identifier: MIT
 * MISSA church interior, drawn in two strips on the fm1-base canvas.
 * Included in the app's unity translation unit for access to cv_*.
 */
#pragma once

#define CHURCH_NAVE RGB(28, 30, 33)
#define CHURCH_WALL RGB(35, 36, 40)
#define CHURCH_STONE RGB(108, 100, 87)
#define CHURCH_EDGE RGB(155, 140, 111)
#define CHURCH_SHADOW RGB(65, 61, 58)
#define CHURCH_INK RGB(246, 235, 210)
#define CHURCH_MUTED RGB(187, 177, 158)
#define CHURCH_BRASS RGB(209, 176, 111)
#define CHURCH_LIGHT RGB(255, 214, 126)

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

static void church_center(int y, const felucca_font_t *font, const char *label, uint16_t color)
{
    int width = 0;
    for (const char *s = label; *s; ++s) width += font->adv[(unsigned char)*s - font->first];
    cv_text((240 - width) / 2, y, font, label, color);
}

static void church_digits(char *text, unsigned length, unsigned value)
{
    while (length) {
        text[--length] = (char)('0' + value % 10);
        value /= 10;
    }
}

static void church_piers(int y, int rows)
{
    for (int side = 0; side < 2; ++side) {
        int x = side ? 222 : 6;
        cv_rect(x, y, 12, rows, CHURCH_SHADOW);
        cv_rect(x + 2, y, 8, rows, CHURCH_STONE);
        cv_rect(x + (side ? 2 : 8), y, 2, rows, CHURCH_EDGE);
        for (int seam = 15; seam < rows; seam += 21)
            cv_rect(x, y + seam, 12, 1, CHURCH_SHADOW);
    }
}

static void church_rose(void)
{
    static const int8_t petals[8][2] = {
        {0,-10}, {7,-7}, {10,0}, {7,7}, {0,10}, {-7,7}, {-10,0}, {-7,-7}
    };
    missa_color c = day_observance.color;
    church_disc(120, 29, 17, CHURCH_EDGE);
    church_disc(120, 29, 15, CHURCH_SHADOW);
    church_disc(120, 29, 13, church_colors[c].shade);
    for (unsigned i = 0; i < 8; ++i) {
        int x = 120 + petals[i][0], y = 29 + petals[i][1];
        church_disc(x, y, 4, CHURCH_NAVE);
        church_disc(x, y, 3, i % 2 ? church_colors[c].cloth : church_colors[c].glass);
    }
    church_disc(120, 29, 5, CHURCH_NAVE);
    church_disc(120, 29, 3, church_colors[c].glass);
}

static void church_day_name(void)
{
    const felucca_font_t *font = &FONT_B;
    const char *name = day_observance.name, *wrap = NULL;
    int width = 0;
    for (const char *p = name; *p; ++p) {
        if (*p == ' ' && width <= 194) wrap = p;
        width += font->adv[(unsigned char)*p - font->first];
    }
    if (width > 194 && wrap) {
        char first[64];
        size_t len = (size_t)(wrap - name);
        memcpy(first, name, len);
        first[len] = 0;
        church_center(62, font, first, CHURCH_INK);
        church_center(78, font, wrap + 1, CHURCH_INK);
    } else {
        church_center(67, font, name, CHURCH_INK);
    }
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
    /* The two curves meet at the apex, then meet the piers vertically. */
    for (int y = 4; y < 80; ++y) {
        int t = y - 4;
        int span = t < 66 ? 113 * t * (132 - t) / (66 * 66) : 113;
        int inner = span > 12 ? span - 12 : 0;
        cv_rect(119 - span, y, 2 * span + 2, 1,
                t % 11 == 0 ? CHURCH_SHADOW : CHURCH_STONE);
        if (span > 10) {
            cv_rect(129 - span, y, 2, 1, CHURCH_EDGE);
            cv_rect(109 + span, y, 2, 1, CHURCH_EDGE);
        }
        if (inner) cv_rect(119 - inner, y, 2 * inner + 2, 1, CHURCH_NAVE);
    }
    cv_rect(18, 80, 204, 16, CHURCH_NAVE);
    church_piers(80, 16);
    church_rose();
    church_center(48, &FONT_XS, date, CHURCH_BRASS);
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
    church_cross(120, 34, 3, CHURCH_BRASS);
    church_candle(77);
    church_candle(163);
    cv_rect(55, 106, 130, 3, CHURCH_SHADOW);
    cv_rect(64, 102, 112, 4, CHURCH_STONE);
    church_frontal(71, 77, 98, 25);
    cv_rect(64, 74, 112, 3, CHURCH_INK);
    church_center(111, &FONT_B, day_observance.rank, CHURCH_INK);
    church_center(128, &FONT_XS, "Sel  Change mode", CHURCH_MUTED);
}

static void church_calendar_body(void)
{
    const char *color = church_colors[day_observance.color].name;
    char sunday[] = "Sunday cycle  A";
    char weekday[] = "Weekday cycle  II";
    sunday[14] = day_observance.sunday_cycle;
    weekday[16] = day_observance.weekday_cycle[1];

    church_center(29, &FONT_B, day_observance.season, CHURCH_INK);
    church_frontal(99, 51, 42, 20);
    church_center(73, &FONT_XS, color, CHURCH_MUTED);
    church_rule(91);
    cv_text(35, 99, &FONT_XS, sunday, CHURCH_INK);
    cv_text(123, 99, &FONT_XS, weekday, CHURCH_INK);
    church_center(123, &FONT_XS,
                  settings.month == 11 && settings.day == 2 ?
                  "Oct +/-  Date     Edit  Colour" : "Oct +/-  Date", CHURCH_MUTED);
}

static void church_pipes(void)
{
    static const uint8_t rises[] = {8,13,18,23,27,23,18,13,8};
    for (unsigned i = 0; i < sizeof rises; ++i) {
        int x = 84 + 8 * (int)i, top = 44 - rises[i] * 5 / 6;
        cv_rect(x, top, 7, 44 - top, CHURCH_SHADOW);
        cv_rect(x + 1, top, 5, 42 - top, CHURCH_STONE);
        cv_rect(x + 1, top, 1, 42 - top, CHURCH_EDGE);
        cv_rect(x + 2, 39, 3, 2, CHURCH_NAVE);
    }
    cv_rect(78, 43, 84, 2, CHURCH_STONE);
}

static int church_pitch_y(unsigned note)
{
    static const uint8_t steps[] = {0,0,1,1,2,3,3,4,4,5,5,6};
    int step = (int)(note / 12) * 7 + steps[note % 12];
    int middle_c = score_selection == 1 ? 78 : 89;
    return middle_c - (step - 35) * 2;
}

static void church_note(const missa_event *event, int x, int first_line, bool sounding)
{
    int y = church_pitch_y(event->note);
    for (int ledger = first_line - 4; ledger >= y; ledger -= 4)
        cv_rect(x - 4, ledger, 9, 1, CHURCH_STONE);
    for (int ledger = first_line + 16; ledger <= y; ledger += 4)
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
    int first_line = score_selection == 1 ? 74 : 77;
    int last_line = first_line + 12;
    for (int y = first_line; y <= last_line; y += 4)
        cv_rect(36, y, 168, 1, CHURCH_STONE);
    int clef = church_pitch_y(60);
    cv_rect(38, clef - 3, 1, 7, CHURCH_BRASS);
    cv_rect(39, clef - 3, 3, 1, CHURCH_BRASS);
    cv_rect(39, clef + 3, 3, 1, CHURCH_BRASS);
    cv_rect(40, clef - 1, 1, 3, CHURCH_BRASS);
    cv_rect(203, first_line, 1, 13, CHURCH_STONE);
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
            church_note(&events[active[part]], 51, first_line, true);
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
        int x = 51 + (int)column * 20;
        if (carry) x = 64 + (int)column * 19;
        church_note(event, x, first_line, i == active[event->part]);
    }
}

static void church_cantus(unsigned cursor, unsigned status)
{
    static const char *const parts[] = {"All parts","Soprano","Alto","Tenor","Bass"};
    static const char *const tones[] = {"Organ","Choir","Bell"};
    static const char *const transport[] = {"Stopped","Playing","Paused"};
    char bpm[] = "000 bpm";
    church_digits(bpm, 3, player.tempo);
    church_pipes();
    church_center(46, &FONT_B, missa_scores[score_selection].title, CHURCH_INK);
    church_staff(cursor, status);
    church_center(105, &FONT_XS, missa_scores[score_selection].source, CHURCH_MUTED);
    cv_text(32, 117, &FONT_XS, transport[status], status ? CHURCH_LIGHT : CHURCH_MUTED);
    church_center(117, &FONT_XS, bpm + (bpm[0] == '0'), CHURCH_INK);
    cv_text(167, 117, &FONT_XS, tones[settings.tone], CHURCH_MUTED);
    cv_text(32, 128, &FONT_XS,
            score_selection == 1 || (score_selection == 2 && !player.part_mode)
                ? parts[player.part_mode] : "Melody", CHURCH_INK);
    cv_text(111, 128, &FONT_XS, "K1 Score / Preset Part", CHURCH_MUTED);
}

/* Five evenly spaced decades, starting at the lower left of the loop. */
static const uint8_t church_beads[55][2] = {
    {115,92}, {107,91}, {98,91}, {89,89}, {81,87}, {74,85}, {67,82}, {60,79}, {55,76}, {50,72}, {46,68},
    {44,64}, {42,60}, {41,56}, {41,52}, {43,48}, {45,44}, {48,40}, {52,36}, {57,32}, {63,29}, {70,26},
    {77,24}, {85,22}, {93,20}, {102,19}, {111,18}, {120,18}, {129,18}, {138,19}, {147,20}, {155,22}, {163,24},
    {170,26}, {177,29}, {183,32}, {188,36}, {192,40}, {195,44}, {197,48}, {199,52}, {199,56}, {198,60}, {196,64},
    {194,68}, {190,72}, {185,76}, {180,79}, {173,82}, {166,85}, {159,87}, {151,89}, {142,91}, {133,91}, {125,92},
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
    if (position >= MISSA_ROSARY_INTRO && position < closing) {
        unsigned step = (position - MISSA_ROSARY_INTRO) % MISSA_ROSARY_DECADE_FATIMA;
        active = (decade - 1) * 11 + (step < 2 ? 0 : bead ? bead : 10);
    }

    for (unsigned i = 0; i < 55; ++i) {
        unsigned next = (i + 1) % 55;
        church_line(church_beads[i][0], church_beads[i][1],
                    church_beads[next][0], church_beads[next][1], CHURCH_STONE);
    }
    for (unsigned i = 0; i < 55; ++i)
        church_disc(church_beads[i][0], church_beads[i][1],
                    i == active || i % 11 == 0 ? 2 : 1,
                    i == active ? CHURCH_LIGHT : CHURCH_BRASS);

    bool at_center = position == 6 || position == closing || position == closing + 1;
    church_disc(120, 93, 3, at_center ? CHURCH_LIGHT : CHURCH_BRASS);
    cv_rect(120, 96, 1, 27, CHURCH_STONE);
    for (unsigned i = 0; i < 4; ++i) {
        bool lit = position == 5 - i;
        church_disc(120, 98 + 5 * (int)i, i == 3 || lit ? 2 : 1,
                    lit ? CHURCH_LIGHT : CHURCH_BRASS);
    }
    church_cross(120, 118, 1, position < 2 || position == closing + 2 ? CHURCH_LIGHT : CHURCH_STONE);

    church_center(31, &FONT_B, mysteries[mystery_set], CHURCH_INK);
    church_center(51, &FONT_XS, missa_rosary_prayer(position, 1), CHURCH_INK);
    if (position >= MISSA_ROSARY_INTRO && position < closing) {
        char label[] = "Decade 0";
        label[7] = (char)('0' + decade);
        church_center(68, &FONT_XS, label, CHURCH_MUTED);
    }
    cv_text(32, 127, &FONT_XS, "Seq  Previous", CHURCH_MUTED);
    cv_text(160, 127, &FONT_XS, "Play  Next", CHURCH_MUTED);
}

static void church_body(unsigned cursor, unsigned status)
{
    static const char *const modes[] = {"Missa", "Calendarium", "Cantus", "Rosarium"};
    cv_begin(240, CHURCH_BODY_ROWS, CHURCH_WALL);
    cv_rect(18, 0, 204, CHURCH_BODY_ROWS, CHURCH_NAVE);
    church_piers(0, CHURCH_BODY_ROWS);
    church_rule(0);
    church_center(3, &FONT_B, modes[settings.mode], CHURCH_BRASS);
    switch (settings.mode) {
    case 0: church_altar(); break;
    case 1: church_calendar_body(); break;
    case 2: church_cantus(cursor, status); break;
    case 3: church_rosary(); break;
    }
    cv_blit(0, CHURCH_BOARD_ROWS);
}
