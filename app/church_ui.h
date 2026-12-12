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

enum {
    CHURCH_BOARD_ROWS = 96, CHURCH_BODY_ROWS = 144,
    CHURCH_LYRIC_Y = 105, CHURCH_TRANSPORT_Y = 123,
    CHURCH_PRAYER_Y = 43, CHURCH_PRAYER_STEP = 20, CHURCH_PRAYER_ROWS = 4
};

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

static uint16_t church_interior(int x, int y, missa_color color)
{
    int dx = 120 - x;
    int beam = 25 - y / 9 - dx / (3 + y / 22);
    if (beam < 0) beam = 0;
    int warmth = 8;
    if (!choosing_date && settings.mode == 0 && y > 116) {
        int candle = x < 77 ? 77 - x : x - 77;
        int height = y < 146 ? 146 - y : y - 146;
        warmth += clamp(31 - candle - height / 2, 0, 31);
    }
    uint16_t glass = church_colors[color].glass;
    return RGB(25 + warmth + beam * (glass >> 11) / 27,
               20 + warmth / 2 + beam * ((glass >> 5) & 63) / 54,
               18 + warmth / 5 + beam * (glass & 31) / 27);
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

static void church_masonry(int offset, int rows, missa_color color)
{
    for (int row = 0; row < rows; ++row) {
        int y = row + offset, inner = church_inner_edge(y);
        if (y < 4) continue;
        int outer = inner > 17 ? inner - 17 : 1;
        if (y < 9) outer = church_inner_edge(y + 4) - 3;

        for (int side = 0; side < 2; ++side) {
            int x = side ? 240 - inner : outer;
            int w = inner - outer;
            for (int column = 0; column < w; ++column) {
                int depth = side ? w - 1 - column : column;
                int course = y < 70 ? y + (70 - y) * depth / 110 : y;
                bool joint = y < 70 ? course % 9 == 4 : (course - 70) % 17 == 0;
                uint16_t face = CHURCH_STONE;
                if (depth < 3 || depth >= w - 3) face = CHURCH_SHADOW;
                else if (depth == 3 || depth == w - 5) face = CHURCH_EDGE;
                else if (depth < w - 6)
                    face = ((course / 17) & 1) ? RGB(121, 109, 93) : RGB(130, 117, 99);
                if (joint) face = RGB(48, 43, 39);
                cv_rect(x + column, row, 1, 1, face);
            }
        }
        for (int x = inner; x < 120; x += 4) {
            int w = x + 4 > 120 ? 120 - x : 4;
            uint16_t lit = church_interior(x, y, color);
            cv_rect(x, row, w, 1, lit);
            cv_rect(240 - x - w, row, w, 1, lit);
        }
    }
}

static void church_rose(missa_color c, int center)
{
    static const int8_t lobes[8][2] = {
        {0,-14}, {10,-10}, {14,0}, {10,10}, {0,14}, {-10,10}, {-14,0}, {-10,-10}
    };
    CHURCH_FIGURE("rose window");
    church_disc(120, center, 23, CHURCH_SHADOW);
    church_disc(120, center, 22, CHURCH_EDGE);
    church_disc(120, center, 20, CHURCH_NAVE);
    church_disc(120, center, 19, church_colors[c].shade);
    for (unsigned i = 0; i < 8; ++i) {
        int dx = lobes[i][0], dy = lobes[i][1];
        int x = 120 + dx, y = center + dy;
        church_line(120, center, 120 + dx * 4 / 3, center + dy * 4 / 3, CHURCH_NAVE);
        for (int radius = 6; radius < 14; ++radius)
            church_disc(120 + dx * radius / 14, center + dy * radius / 14,
                        1 + (radius - 6) / 2, CHURCH_NAVE);
        for (int radius = 7; radius < 14; ++radius)
            church_disc(120 + dx * radius / 14, center + dy * radius / 14,
                        (radius - 6) / 2, church_colors[c].cloth);
        church_disc(x, y, 6, CHURCH_NAVE);
        church_disc(x, y, 5, i % 2 ? church_colors[c].cloth : church_colors[c].glass);
        church_line(x - dy / 4, y + dx / 4, x + dy / 4, y - dx / 4, CHURCH_SHADOW);
    }
    church_disc(120, center, 7, CHURCH_NAVE);
    church_disc(120, center, 5, church_colors[c].glass);
    church_disc(120, center, 2, church_colors[c].cloth);
    CHURCH_FIGURE(NULL);
}

static void church_day_name(int y)
{
    const char *name = day_observance.name;
    if (church_width(&FONT_B, name) <= 190) {
        church_center(y, &FONT_B, name, CHURCH_INK);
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
    church_center(y - 4, font, first, CHURCH_INK);
    church_center(y + 8, font, wrap + 1, CHURCH_INK);
}

static void church_date_label(char *date)
{
    static const char *const months[] = {"Jan","Feb","Mar","Apr","May","Jun",
                                         "Jul","Aug","Sep","Oct","Nov","Dec"};
    church_digits(date, 2, settings.day);
    memcpy(date + 3, months[settings.month - 1], 3);
    church_digits(date + 7, 4, settings.year);
}

static void church_board(void)
{
    char date[] = "00 XXX 0000";
    church_date_label(date);
    cv_begin(240, CHURCH_BOARD_ROWS, CHURCH_WALL);
    church_masonry(0, CHURCH_BOARD_ROWS, day_observance.color);
    church_rose(day_observance.color, choosing_date ? 51 : 34);
    if (!choosing_date) {
        church_center(55, &FONT_XS, date, CHURCH_BRASS);
        church_day_name(72);
    }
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
    church_center(122, &FONT_XS, "Turn SELECT to change the day", CHURCH_MUTED);
}

/* Diatonic coordinates count from MIDI C-1. B-flat shares B's position. */
static int church_pitch(unsigned note)
{
    static const uint8_t steps[] = {0,0,1,1,2,3,3,4,4,5,5,6};
    return (int)(note / 12) * 7 + steps[note % 12];
}

typedef struct {
    int y, pitch, half_space, lines;
    char clef;
} church_stave;

static void church_draw_stave(church_stave stave)
{
    for (int line = 0; line < stave.lines; ++line)
        cv_rect(36, stave.y + line * 2 * stave.half_space, 168, 1, CHURCH_STONE);
    int y = stave.y;
    if (stave.clef == 'C') {
        /* The opening of the chant C clef straddles the top line (C5). */
        cv_rect(40, y - 9, 2, 19, CHURCH_BRASS);
        cv_rect(42, y - 9, 8, 5, CHURCH_BRASS);
        cv_rect(42, y + 5, 8, 5, CHURCH_BRASS);
    } else if (stave.clef == 'F') {
        y += 2 * stave.half_space;
        church_disc(44, y, 3, CHURCH_BRASS);
        church_line(47, y + 1, 45, y + 6, CHURCH_BRASS);
        church_line(45, y + 6, 40, y + 10, CHURCH_BRASS);
        church_disc(52, y - 3, 1, CHURCH_BRASS);
        church_disc(52, y + 3, 1, CHURCH_BRASS);
    } else {
        y += 6 * stave.half_space;
        static const int8_t path[][2] = {
            {0,5},{-4,4},{-6,1},{-5,-3},{0,-8},{4,-13},{4,-18},
            {2,-20},{0,-17},{-1,-12},{1,-3},{3,7},{2,12},{-1,14},{-4,12}
        };
        for (unsigned i = 1; i < sizeof path / sizeof *path; ++i)
            church_line(46 + path[i-1][0], y + path[i-1][1],
                        46 + path[i][0], y + path[i][1], CHURCH_BRASS);
        church_disc(46, y, 4, CHURCH_BRASS);
        church_disc(46, y, 2, CHURCH_NAVE);
    }
}

static void church_note(const missa_event *event, int x, church_stave stave,
                        bool sounding, bool ensemble)
{
    int y = stave.y - (church_pitch(event->note) - stave.pitch) * stave.half_space;
    int spacing = 2 * stave.half_space;
    int bottom = stave.y + (stave.lines - 1) * spacing;
    for (int ledger = stave.y - spacing; ledger >= y; ledger -= spacing)
        cv_rect(x - 5, ledger, 11, 1, CHURCH_STONE);
    for (int ledger = bottom + spacing; ledger <= y; ledger += spacing)
        cv_rect(x - 5, ledger, 11, 1, CHURCH_STONE);

    uint16_t ink = sounding ? CHURCH_LIGHT : CHURCH_INK;
    if (ensemble && (event->part & 1u) && !sounding) ink = CHURCH_MUTED;
    if (event->note % 12 == 10) {
        cv_rect(x - 8, y - 5, 1, 8, ink);
        cv_rect(x - 7, y, 2, 3, ink);
    }
    if (stave.clef == 'C') {
        cv_rect(x - 2, y - 2, 6, 6, ink);
    } else {
        bool down = ensemble ? (event->part & 1u) != 0 : y < stave.y + 4 * stave.half_space;
        cv_rect(x - 3, y - 1, 7, 3, ink);
        cv_rect(x - 2, y - 2, 5, 5, ink);
        int stem = 10;
#ifdef MISSA_HYMN_VERSES
        /* Shorten low down-stems where the lyric lane begins. */
        if (ensemble && down) stem = clamp(98 - y, 1, stem);
#endif
        cv_rect(down ? x - 3 : x + 3, down ? y : y - stem, 1, stem + 1, ink);
    }
}

static bool church_visible_note(const missa_event *event)
{
    return event->on && (!player.part_mode || event->part + 1u == player.part_mode);
}

static bool church_bass_staff(const missa_event *event)
{
    /* The low editorial alto notes read more clearly on the bass staff. */
    return event->part >= 2 || (event->part == 1 && event->note < 57);
}

static void church_staff(unsigned cursor, bool chant, bool ensemble)
{
    const missa_event *events = missa_scores[score_selection].events;
    unsigned count = missa_scores[score_selection].count;
    church_stave upper = {45, 45, 2, 5, 'G'}; /* F5 */
    church_stave lower = {75, 33, 2, 5, 'F'}; /* A3 */
    church_stave single = {58, 45, 3, 5, 'G'};
    if (chant) single = (church_stave){65, 42, 4, 4, 'C'};
    else if (player.part_mode >= 2) single = (church_stave){54, 33, 3, 5, 'F'};

    CHURCH_FIGURE("staff");
    if (ensemble) {
        church_draw_stave(upper);
        church_draw_stave(lower);
        cv_rect(36, upper.y, 1, lower.y + 16 - upper.y + 1, CHURCH_STONE);
    } else church_draw_stave(single);
    CHURCH_FIGURE(NULL);
    CHURCH_FIGURE("notes");

    /* Advance the window one onset at a time, keeping two previous onsets. */
    unsigned active[4] = {count, count, count, count};
    unsigned seen = 0, current = 0;
    for (unsigned i = cursor; i && (seen != 15 || !current);) {
        const missa_event *event = &events[--i];
        unsigned bit = 1u << event->part;
        if (!(seen & bit) && church_visible_note(event)) active[event->part] = i;
        if (church_visible_note(event) && !current) current = i + 1;
        seen |= bit;

    }

    unsigned start = 0;
    int tick = -1, context = 0;
    for (unsigned i = current; i;) {
        const missa_event *event = &events[--i];
        if (!church_visible_note(event)) continue;
        if (event->tick != tick && context++ == 3) break;
        tick = event->tick;
        start = i;
    }

    int x = ensemble ? 48 : 45;
    tick = -1;
    for (unsigned i = start; i < count; ++i) {
        const missa_event *event = &events[i];
        if (!church_visible_note(event)) continue;
        if (event->tick != tick) {
            x += ensemble ? 27 : 18;
            if (x > 190) break;
            tick = event->tick;
        }
        bool bass = church_bass_staff(event);
        church_stave stave = ensemble ? (bass ? lower : upper) : single;
        int offset = ensemble ? (event->part & 1u ? 5 : -5) : 0;
        if (ensemble && bass && event->part == 1) offset = -13;
        church_note(event, x + offset, stave, i == active[event->part], ensemble);
    }
    CHURCH_FIGURE(NULL);
}

static bool church_caption_break(const char *label)
{
    return *label == ' ' || *label == '\n';
}

static int church_caption_x(const missa_caption *words, unsigned start, unsigned index)
{
    int x = 0;
    for (unsigned i = start; i <= index; ++i) {
        const char *label = words[i].text;
        if (i == start && church_caption_break(label)) ++label;
        int width = church_width(&FONT_XS, label);
        if (i == index)
            return x + (width + (*label == ' ' ? church_width(&FONT_XS, " ") : 0)) / 2;
        x += width;
    }
    return x;
}

/* Build one caption line at word boundaries, keeping the syllable positions
 * even when a word spans several note groups. */
static unsigned church_caption_line(const missa_caption *words, unsigned count,
                                    unsigned start, char line[64])
{
    unsigned i = start, used = 0;
    int width = 0;
    while (i < count) {
        const char *label = words[i].text;
        if (i > start && *label == '\n') break;
        int word_width = 0;
        unsigned end = i, bytes = 0;
        do {
            const char *syllable = words[end].text;
            if (end == start && church_caption_break(syllable)) ++syllable;
            for (const char *ch = syllable; *ch; ++ch) ++bytes;
            word_width += church_width(&FONT_XS, syllable);
            ++end;
        } while (end < count && !church_caption_break(words[end].text));
        if (width + word_width > 174 || used + bytes >= 64) break;
        for (; i < end; ++i) {
            if (i == start && church_caption_break(label)) ++label;
            while (*label) line[used++] = *label++;
            if (i + 1 < end) label = words[i + 1].text;
        }
        width += word_width;
    }
    line[used] = 0;
    return i;
}

static unsigned church_caption_active(const missa_caption *words, unsigned count, unsigned time)
{
    unsigned lo = 0, hi = count;
    while (lo + 1 < hi) {
        unsigned mid = (lo + hi) / 2;
        if (words[mid].start > time) hi = mid;
        else lo = mid;
    }
    return lo;
}

static void church_caption_dot(const missa_caption *words, unsigned start, unsigned end,
                               unsigned active, unsigned time, unsigned hop, int y, int width)
{
    int x = church_caption_x(words, start, active);
    if (active + 1 < end) {
        unsigned next = words[active + 1].start;
        unsigned lead = next - words[active].start;
        if (lead > hop) lead = hop;
        /* Hold through the earlier notes of a melisma. */
        if (lead && time + lead > next && time < next) {
            int u = 256 - (int)((next - time) * 256 / lead);
            int ease = u * u * (768 - 2 * u) / 65536;
            x += (church_caption_x(words, start, active + 1) - x) * ease / 256;
            y -= 4 * u * (256 - u) * 3 / 65536;
        }
    }
    CHURCH_FIGURE("word dot");
    x += (240 - width) / 2;
    cv_rect(x - 1, y - 2, 3, 5, CHURCH_LIGHT);
    cv_rect(x - 2, y - 1, 5, 3, CHURCH_LIGHT);
    CHURCH_FIGURE(NULL);
}

static void church_caption_draw(const missa_caption *words, unsigned start, unsigned end,
                                unsigned active, unsigned time, unsigned hop,
                                int y, const char *line)
{
    int width = church_width(&FONT_XS, line);
    int x = (240 - width) / 2;
    CHURCH_FIGURE("caption");
    for (unsigned i = start; i < end; ++i) {
        const char *label = words[i].text;
        if (i == start && church_caption_break(label)) ++label;
        x = cv_text(x, y, &FONT_XS, label, i == active ? CHURCH_LIGHT : CHURCH_INK);
    }
    CHURCH_FIGURE(NULL);
    if (active >= start && active < end)
        church_caption_dot(words, start, end, active, time, hop, y, width);
}

static void church_cantus(unsigned cursor, unsigned status)
{
    static const char *const parts[] = {"All parts","Soprano","Alto","Tenor","Bass"};
    static const char *const tones[] = {"Organ","Choir","Bell"};
    static const char *const transport[] = {"Stopped","Playing","Paused"};
    bool ensemble = score_selection == 1 && !player.part_mode;
    bool chant = score_selection != 1 && score_selection != 2;
    char line[48];
    char bpm[] = "000 bpm / ";
    church_digits(bpm, 3, player.tempo);
    char *end = church_append(line, transport[status]);
    end = church_append(end, " / ");
    end = church_append(end, bpm + (bpm[0] == '0'));
    church_append(end, tones[settings.tone]);
    church_center(17, &FONT_B, missa_scores[score_selection].title, CHURCH_INK);
    if (!ensemble)
        church_center(31, &FONT_XS, score_selection == 1 ? parts[player.part_mode] :
                      missa_scores[score_selection].source, CHURCH_MUTED);
    church_staff(status ? cursor : 0, chant, ensemble);
    unsigned count;
    const missa_caption *words = score_words(&count);
    if (count) {
        unsigned active = church_caption_active(words, count, shown_score_tick);
        unsigned start = 0, next;
        char lyrics[64];
        while ((next = church_caption_line(words, count, start, lyrics)) <= active && next > start)
            start = next;
        if (next > start)
            church_caption_draw(words, start, next, status ? active : count,
                                shown_score_tick, player.tempo * 96u / 750u,
                                CHURCH_LYRIC_Y, lyrics);
    }
    church_center(CHURCH_TRANSPORT_Y, &FONT_XS, line, status == 1 ? CHURCH_LIGHT : CHURCH_MUTED);
}

/* Equal arc-length steps around a 58 × 42 px ellipse, with a gap for the medal.
 * The first bead of each decade (every eleventh station) is larger. */
static const uint8_t church_beads[55][2] = {
    {112,104}, {109,104}, {107,103}, {105,102}, {102,101}, {100,99}, {98,98}, {96,96},
    {94,94}, {93,92}, {92,89}, {91,87}, {91,84}, {91,81}, {92,79}, {93,76},
    {94,74}, {96,72}, {98,70}, {100,69}, {102,67}, {105,66}, {107,65}, {110,64},
    {112,64}, {115,63}, {117,63}, {120,63}, {123,63}, {125,63}, {128,64}, {130,64},
    {133,65}, {135,66}, {138,67}, {140,69}, {142,70}, {144,72}, {146,74}, {147,76},
    {148,79}, {149,81}, {149,84}, {149,87}, {148,89}, {147,92}, {146,94}, {144,96},
    {142,98}, {140,99}, {138,101}, {135,102}, {133,103}, {130,104}, {128,104},
};

static void church_lit_bead(int x, int y, int radius)
{
    church_disc(x, y, radius + 2, RGB(98, 69, 37));
    church_disc(x, y, radius + 1, RGB(161, 116, 58));
    church_disc(x, y, radius, CHURCH_LIGHT);
    church_disc(x - 1, y - 1, 1, CHURCH_INK);
}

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
    church_center(17, &FONT_B, mysteries[mystery_set], CHURCH_INK);
    if (in_decade) {
        char mystery[48] = "0. ";
        church_digits(mystery, 1, decade);
        church_append(mystery + 3, missa_mystery_name(mystery_set, decade));
        church_center(31, &FONT_XS, mystery, CHURCH_MUTED);
    }
    church_center(44, &FONT_XS, missa_rosary_prayer(position, 1), CHURCH_INK);

    CHURCH_FIGURE("rosary");
    for (unsigned i = 0; i < 54; ++i)
        church_line(church_beads[i][0], church_beads[i][1],
                    church_beads[i + 1][0], church_beads[i + 1][1], CHURCH_STONE);
    church_line(120, 101, church_beads[0][0], church_beads[0][1], CHURCH_STONE);
    church_line(120, 101, church_beads[54][0], church_beads[54][1], CHURCH_STONE);
    for (unsigned i = 0; i < 55; ++i) {
        if (i == active) continue;
        int x = church_beads[i][0], y = church_beads[i][1];
        if (i % 11 == 0) church_disc(x, y, 3, CHURCH_BRASS);
        else church_disc(x, y, 1, CHURCH_BRASS);
    }
    if (active < 55)
        church_lit_bead(church_beads[active][0], church_beads[active][1], active % 11 ? 3 : 4);

    bool at_center = position == 6 || position == closing || position == closing + 1;
    if (at_center) church_lit_bead(120, 101, 5);
    else church_disc(120, 101, 5, CHURCH_BRASS);
    church_disc(120, 101, 3, CHURCH_NAVE);
    cv_rect(118, 100, 5, 1, CHURCH_BRASS);
    cv_rect(120, 98, 1, 7, CHURCH_BRASS);
    church_line(120, 106, 120, 125, CHURCH_STONE);
    for (unsigned i = 0; i < 4; ++i) {
        int y = 108 + 5 * (int)i;
        if (position == 5 - i) church_lit_bead(120, y, 2);
        else church_disc(120, y, i == 3 ? 2 : 1, CHURCH_BRASS);
    }
    bool at_cross = position < 2 || position == closing + 2;
    if (at_cross) church_disc(120, 130, 6, RGB(119, 82, 41));
    uint16_t cross = at_cross ? CHURCH_LIGHT : CHURCH_BRASS;
    cv_rect(119, 124, 3, 12, cross);
    cv_rect(115, 127, 11, 2, cross);
    church_disc(120, 126, 1, CHURCH_INK);
    church_line(116, 127, 120, 129, CHURCH_INK);
    church_line(124, 127, 120, 129, CHURCH_INK);
    cv_rect(120, 129, 1, 4, CHURCH_INK);
    CHURCH_FIGURE(NULL);
}

#include "prayer_texts.h"

static void church_heard_prayer(const missa_recording *recording)
{
    unsigned time = shown_speech_clock * 20;
    unsigned active = church_caption_active(recording->words, recording->count, time);
    enum { ROWS = CHURCH_PRAYER_ROWS };
    char lines[ROWS][64];
    unsigned boundaries[ROWS + 1] = {0};
    unsigned row = 0;
    for (;;) {
        unsigned start = boundaries[row];
        unsigned next = church_caption_line(recording->words, recording->count, start, lines[row]);
        boundaries[++row] = next;
        if (next == recording->count || next == start) break;
        if (row == ROWS) {
            if (next > active) break;
            boundaries[0] = next;
            row = 0;
        }
    }
    for (unsigned i = 0; i < row; ++i)
        church_caption_draw(recording->words, boundaries[i], boundaries[i + 1],
                            active, time, 80, CHURCH_PRAYER_Y + CHURCH_PRAYER_STEP * (int)i, lines[i]);
}

/* Shared line wrapping for prayers, Gospel pages and citations. */
static const char *church_read_line(const char *text, char line[64], int limit)
{
    unsigned length = 0, split = 0;
    int width = 0;
    while (text[length] && length < 63) {
        if (text[length] == ' ') split = length;
        width += FONT_XS.adv[(unsigned char)text[length] - FONT_XS.first];
        if (width > limit) break;
        ++length;
    }
    if (text[length] && split) length = split;
    memcpy(line, text, length);
    line[length] = 0;
    text += length;
    while (*text == ' ') ++text;
    return text;
}

static unsigned church_read_page(const char *text, unsigned *page, bool count_all)
{
    char rows[CHURCH_PRAYER_ROWS][64];
    unsigned current = 0;
    for (;;) {
        unsigned count = 0;
        while (*text && count < CHURCH_PRAYER_ROWS)
            text = church_read_line(text, rows[count++], 174);
        if (current == *page || (current < *page && !*text)) {
            *page = current;
            for (unsigned i = 0; i < count; ++i)
                church_center(CHURCH_PRAYER_Y + CHURCH_PRAYER_STEP * (int)i, &FONT_XS, rows[i], CHURCH_INK);
            if (!count_all) return current + (*text != 0);
        }
        if (!*text) return current;
        ++current;
    }
}

static void church_prayer_text(void)
{
    const char *name = missa_rosary_prayer(settings.rosary_pos, 1);
    if (settings.rosary_pos >= 3 && settings.rosary_pos <= 5) name = "HAIL MARY";
    church_center(20, &FONT_B, name, CHURCH_INK);
    const missa_recording *recording = &missa_recordings[prayer_recording(settings.rosary_pos)];
    if (bead_started && recording->frames) {
        church_heard_prayer(recording);
        return;
    }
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

    unsigned page = prayer_page;
    unsigned last = church_read_page(text, &page, false);
    prayer_page = (uint8_t)page;
    if (page || last) {
        char number[] = "Page 0";
        church_digits(number + 5, 1, prayer_page + 1);
        church_center(123, &FONT_XS, number, CHURCH_MUTED);
    }
}

static void church_page_number(unsigned page, unsigned last, int x, int y)
{
    char number[] = "00/00";
    church_digits(number, 2, page + 1);
    church_digits(number + 3, 2, last + 1);
    if (last < 9) {
        number[2] = '/';
        number[3] = number[4];
        number[4] = 0;
    }
    cv_text(x, y, &FONT_XS, number + (page < 9), CHURCH_MUTED);
}

static void church_gospel(void)
{
    const char *ref = missa_reference_text + missa_gospels[lectio_gospel].ref;
    church_center(21, &FONT_XS, ref, CHURCH_INK);
    lectio_last_page = church_read_page(lectio_text, &lectio_page, true);
    church_page_number(lectio_page, lectio_last_page, 34, 123);
    church_center(123, &FONT_XS,
                  lectio_page < lectio_last_page ? "SELECT to turn" : "PLAY to return", CHURCH_BRASS);
}

static void church_lectio(void)
{
    static const char *const labels[] = {"First Reading", "Psalm", "Second Reading", "Gospel"};
    const missa_reading *reading = &missa_readings[lectio_reading(lectio_variant)];
    if (reading == missa_readings) {
        church_center(52, &FONT_XS, "2026 to 2030 readings", CHURCH_INK);
        church_center(123, &FONT_XS, "Read in a Catholic missal", CHURCH_MUTED);
        return;
    }
    enum { ROWS = 5 };
    unsigned page = 0, row = 0;
    for (unsigned field = 0; field < MISSA_COUNT(labels); ++field) {
        const char *ref = missa_reference_text + reading->ref[field];
        if (!*ref) continue;
        bool first = true;
        while (*ref) {
            if (row == ROWS) {
                ++page;
                row = 0;
            }
            char line[64];
            ref = church_read_line(ref, line, 91);
            if (page == lectio_page) {
                int y = 23 + 16 * (int)row;
                if (first || !row) cv_text(33, y, &FONT_XS, labels[field], CHURCH_MUTED);
                cv_text(117, y, &FONT_XS, line, CHURCH_INK);
            }
            ++row;
            first = false;
        }
    }
    lectio_last_page = page;
    bool alternate = lectio_reading(1) || lectio_reading(2);
    if (page) {
        church_page_number(lectio_page, page, 33, 4);
        cv_text(33, 105, &FONT_XS, "Turn SELECT", CHURCH_MUTED);
        if (alternate) cv_text(130, 105, &FONT_XS, "EDIT for others", CHURCH_MUTED);
    } else if (alternate) {
        church_center(105, &FONT_XS, "EDIT for other readings", CHURCH_MUTED);
    }
    church_center(123, &FONT_XS,
                  reading->gospel ? "PLAY to read Gospel" : "Read in a Catholic missal", CHURCH_BRASS);
}

static void church_body(unsigned cursor, unsigned status)
{
    static const char *const modes[] = {"Missa", "Calendarium", "Cantus", "Rosarium", "Lectio"};
    cv_begin(240, CHURCH_BODY_ROWS, CHURCH_WALL);
    church_masonry(CHURCH_BOARD_ROWS, CHURCH_BODY_ROWS, day_observance.color);
    church_rule(0);
    if (choosing_date) {
        static const char *const weekdays[] = {
            "MONDAY", "TUESDAY", "WEDNESDAY", "THURSDAY", "FRIDAY", "SATURDAY", "SUNDAY"
        };
        char date[] = "00 XXX 0000";
        church_date_label(date);
        date[4] -= 'a' - 'A';
        date[5] -= 'a' - 'A';
        church_center(3, &FONT_B, "Today", CHURCH_BRASS);
        church_center(23, &FONT_L,
                      weekdays[missa_calendar_weekday(settings.year, settings.month, settings.day)],
                      CHURCH_INK);
        church_center(55, &FONT_L, date, CHURCH_INK);
        church_day_name(91);
        church_center(120, &FONT_XS, "PLAY to begin", CHURCH_BRASS);
        cv_blit(0, CHURCH_BOARD_ROWS);
        return;
    }
    const char *title = modes[settings.mode];
    if (settings.mode == MODE_LECTIO) {
        if (lectio_gospel) title = "Gospel";
        else if (lectio_variant) title = "Other readings";
    }
    church_center(3, &FONT_B, title, CHURCH_BRASS);
    switch (settings.mode) {
    case 0: church_altar(); break;
    case 1: church_calendar_body(); break;
    case 2: church_cantus(cursor, status); break;
    case 3:
        if (prayer_text) church_prayer_text();
        else church_rosary();
        break;
    case MODE_LECTIO:
        if (lectio_gospel) church_gospel();
        else church_lectio();
        break;
    }
    cv_blit(0, CHURCH_BOARD_ROWS);
}
