/* SPDX-License-Identifier: MIT
 * MISSA musical prayerbook for fm1-base.
 * This source uses the platform's unity-build graphical API.
 */
#include <stdint.h>
#include <stddef.h>
#include "fastmath.h"
#include "calendar.h"
#include "rosary_steps.h"
#include "music_engine.h"
#include "salve_regina_score.h"
#include "holy_god_score.h"
#include "alma_score.h"
#include "ave_regina_score.h"
#include "regina_caeli_score.h"
#include "voice_player.h"
#include "lectionary.h"
#define MISSA_MAGIC 0x4153534Du
typedef struct {
    uint32_t magic;
    uint16_t year;
    uint8_t month, day, mode, rosary_pos, tone, mystery, score, tempo, part, version;
} missa_settings_t;
static missa_settings_t settings, saved_settings;
static bool choosing_date, date_pending;
static uint32_t date_changed_at, day_started_at;
enum { DATE_SAVE_MS = 3000, DAY_MS = 86400000 };
static uint32_t previous_buttons;
static uint8_t redraw;
static float phase, level, live_increment, timbre_gain[3] = {1.0f, 0.0f, 0.0f};
static missa_player player;
static uint8_t score_selection;
#ifdef MISSA_HYMN_VERSES
static unsigned hymn_verse;
#endif
/* Engineering test sequence: C-major arpeggio and simultaneous triad, NOT sacred repertoire. */
static const missa_event test_score[] = {
    {0,60,100,1,0},{96,60,0,0,0},{96,64,100,1,0},{192,64,0,0,0},
    {192,67,100,1,0},{288,67,0,0,0},{288,60,92,1,0},{288,64,92,1,1},
    {288,67,92,1,2},{480,60,0,0,0},{480,64,0,0,1},{480,67,0,0,2}
};
static const missa_caption test_words[] = {
    {0,96," Do"},{96,192," Mi"},{192,288," Sol"},{288,480," Do-Mi-Sol"}
};
static int32_t live_note = -1;
static uint32_t held_keys;
static uint8_t mystery_set;
static unsigned calendar_choice;
static uint8_t prayer_page;
static bool prayer_text;
enum { MODE_LECTIO = 4, MODE_COUNT };
static unsigned lectio_page, lectio_last_page, lectio_gospel;
static unsigned lectio_variant;
static char lectio_text[MISSA_GOSPEL_BUFFER];

static void lectio_reset(void)
{
    lectio_page = lectio_last_page = lectio_gospel = lectio_variant = 0;
}

static unsigned lectio_reading(unsigned variant)
{
    const uint16_t *day = missa_lectionary_day(settings.year, settings.month, settings.day, calendar_choice);
    if (!day) return 0;
    unsigned primary = day[0];
    if (variant == 1) return day[1];
    if (variant) return missa_readings[primary].alternate;
    return primary;
}

static void lectio_turn(int delta)
{
    if (!delta) return;
    lectio_page = (unsigned)clamp((int)lectio_page + clamp(delta, -32767, 32767),
                                 0, (int)lectio_last_page);
    redraw = 1;
}
static missa_speech speech;
static volatile unsigned speech_request;
static volatile uint32_t speech_clock;
static uint32_t shown_speech_clock;
static bool bead_started;
static bool board_dirty;
static bool all_souls_black;
static missa_observance day_observance;
/* Audio publishes the number of dispatched events once per block. The UI
 * derives note highlights from the immutable score, without reading voices. */
static volatile uint32_t audible_cursor;
static volatile uint32_t audible_clock;
static unsigned shown_score_tick;
static volatile bool next_note_requested;

static unsigned prayer_recording(unsigned position)
{
    static const uint8_t intro[] = {1,6,2,3,3,3,4};
    static const uint8_t closing[] = {7,8,1};
    if (position < MISSA_ROSARY_INTRO) return intro[position];
    unsigned step = position - MISSA_ROSARY_INTRO;
    if (step >= 5 * MISSA_ROSARY_DECADE_FATIMA)
        return closing[step - 5 * MISSA_ROSARY_DECADE_FATIMA];
    step %= MISSA_ROSARY_DECADE_FATIMA;
    if (step < 2) return step ? 2 : 0;
    return step < 12 ? 3 : step == 12 ? 4 : 5;
}

static void date_changed(uint32_t now)
{
    date_changed_at = now;
    date_pending = true;
    calendar_choice = 0;
    lectio_reset();
    board_dirty = true;
    redraw = 1;
}

static void date_step(int dir, uint32_t now) {
    if (dir > 0) {
        if (settings.year == 2199 && settings.month == 12 && settings.day == 31) return;
        if (++settings.day > missa_days_in_month(settings.year,settings.month)) {
            settings.day=1;
            if (++settings.month>12) {settings.month=1;settings.year++;}
        }
    } else {
        if (settings.year == 1900 && settings.month == 1 && settings.day == 1) return;
        if (settings.day>1) settings.day--;
        else {
            if (settings.month==1) {settings.month=12;settings.year--;}
            else settings.month--;
            settings.day=(uint8_t)missa_days_in_month(settings.year,settings.month);
        }
    }
    date_changed(now);
}

static void date_knobs(int day_delta, int month_delta, int year_delta, uint32_t now)
{
    int year = settings.year + clamp(year_delta, -299, 299);
    int month = settings.month + clamp(month_delta, -11, 11);
    year = clamp(year, 1900, 2199);
    month = clamp(month, 1, 12);
    int day = clamp(settings.day, 1, missa_days_in_month(year, month));
    day = clamp(day + clamp(day_delta, -30, 30), 1, missa_days_in_month(year, month));
    if (day == settings.day && month == settings.month && year == settings.year) return;
    settings.year = year;
    settings.month = month;
    settings.day = day;
    date_changed(now);
}

static const struct {
    const missa_event *events;
    uint16_t count, end;
    const char *title, *source;
    const missa_caption *words;
    uint16_t word_count;
} missa_scores[] = {
    {missa_salve_regina, MISSA_SALVE_COUNT, MISSA_SALVE_END,
     "Salve Regina", "Simple tone / GregoBase", missa_salve_regina_words, MISSA_COUNT(missa_salve_regina_words)},
    {missa_holy_god, MISSA_HOLY_GOD_COUNT, MISSA_HOLY_GOD_END,
     "Holy God, We Praise Thy Name", "Grosser Gott / 1869", NULL, 0},
    {test_score, sizeof test_score / sizeof *test_score, 480,
     "Arpeggio and chord", "Practice exercise", test_words, MISSA_COUNT(test_words)},
    {missa_alma, MISSA_ALMA_COUNT, MISSA_ALMA_END,
     "Alma Redemptoris Mater", "Simple tone / GregoBase", missa_alma_words, MISSA_COUNT(missa_alma_words)},
    {missa_ave_regina, MISSA_AVE_REGINA_COUNT, MISSA_AVE_REGINA_END,
     "Ave Regina Caelorum", "Simple tone / GregoBase", missa_ave_regina_words, MISSA_COUNT(missa_ave_regina_words)},
    {missa_regina_caeli, MISSA_REGINA_CAELI_COUNT, MISSA_REGINA_CAELI_END,
     "Regina Caeli", "Simple tone / GregoBase", missa_regina_caeli_words, MISSA_COUNT(missa_regina_caeli_words)},
};

enum { SCORE_COUNT = sizeof missa_scores / sizeof *missa_scores };
static const missa_caption *score_words(unsigned *count)
{
#ifdef MISSA_HYMN_VERSES
    if (score_selection == 1) {
        *count = MISSA_HYMN_WORDS;
        return missa_holy_god_verses[hymn_verse];
    }
#endif
    *count = missa_scores[score_selection].word_count;
    return missa_scores[score_selection].words;
}

static unsigned part_count(unsigned score)
{
    return score == 1 ? 5u : 2u;
}

static unsigned suggested_score(void)
{
    if (settings.month == 12 || settings.month == 1 ||
        day_observance.season[0] == 'A' ||
        (settings.month == 2 && settings.day <= 2)) return 3;
    if (day_observance.season[0] == 'E') return 5;
    if (day_observance.season[0] == 'L' || day_observance.season[0] == 'T' ||
        (settings.month == 2 || settings.month == 3)) return 4;
    return 0;
}

static void save(bool all, uint32_t now)
{
    missa_settings_t record = all ? settings : saved_settings;
    record.year = settings.year;
    record.month = settings.month;
    record.day = settings.day;
    if (all) {
        record.score = score_selection;
        record.tempo = (uint8_t)player.tempo;
        record.part = player.part_mode;
    }
    if (plat_store_save(OBJ_SETTINGS, &record, sizeof record) == 0) {
        saved_settings = record;
        date_pending = false;
    } else if (date_pending) {
        date_changed_at = now; /* Retry a pending date at the same rate as edits. */
    }
}

/* A fresh install starts on the day the firmware was built (the FM-1 has no
 * calendar clock), so the first screen is close to today. */
static void missa_build_date(int *y, int *m, int *d)
{
    static const char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    const char *b = __DATE__; /* "Mmm dd yyyy" */
    int i;
#ifdef MISSA_FRESH_DATE_Y
    /* Screenshots and tests pin the date so they are repeatable. */
    *y = MISSA_FRESH_DATE_Y; *m = MISSA_FRESH_DATE_M; *d = MISSA_FRESH_DATE_D;
    (void)months; (void)b; (void)i;
    return;
#endif
    *m = 11; *d = 2; *y = 2026;
    for (i = 0; i < 12; i++)
        if (b[0] == months[i*3] && b[1] == months[i*3+1] && b[2] == months[i*3+2]) { *m = i + 1; break; }
    *d = (b[4] == ' ' ? 0 : (b[4] - '0') * 10) + (b[5] - '0');
    *y = (b[7]-'0')*1000 + (b[8]-'0')*100 + (b[9]-'0')*10 + (b[10]-'0');
}

void app_init(void)
{
    const int legacy_size = 12;
    missa_settings_t loaded = {0};
    int count = plat_store_load(OBJ_SETTINGS, &loaded, sizeof loaded);
    int by, bm, bd;
    missa_build_date(&by, &bm, &bd);
    settings = (missa_settings_t){.magic=MISSA_MAGIC, .year=by, .month=bm, .day=bd,
                                  .tempo=100, .version=1};
    if ((count == legacy_size || (count == (int)sizeof loaded && loaded.version == 1)) &&
        loaded.magic == MISSA_MAGIC && loaded.year >= 1900 && loaded.year <= 2199 &&
        loaded.month >= 1 && loaded.month <= 12 && loaded.day >= 1 &&
        loaded.day <= missa_days_in_month(loaded.year, loaded.month) &&
        loaded.mode < MODE_COUNT && loaded.tone <= 2) {
        settings = loaded;
        if (count == legacy_size) {
            settings.version = 1;
            settings.mystery = 0; /* The legacy padding byte held no setting. */
            settings.tempo = 100;
        }
    }
    if (settings.rosary_pos >= missa_rosary_length(1)) settings.rosary_pos = 0;
    if (settings.mystery > 4) settings.mystery = 0;
    saved_settings = settings;
    choosing_date = true;
    date_pending = false;
    calendar_choice = 0;
    lectio_reset();
    all_souls_black = false;
    board_dirty = true;
    redraw = 1;
    previous_buttons = 0;
    score_selection = settings.score < SCORE_COUNT ? settings.score : 0;
    player.tempo = settings.tempo >= 40 && settings.tempo <= 200 ? settings.tempo : 100;
    player.part_mode = settings.part < part_count(score_selection) ? settings.part : 0;
    player.timbre = settings.tone;
    for (unsigned tone = 0; tone < 3; ++tone) timbre_gain[tone] = settings.tone == tone;
}
void app_panic(void) {
    live_note=-1;
    level=0.0f;
    missa_player_clear(&player);
    for (unsigned i = 0; i < MISSA_VOICES; ++i) player.voices[i].env = 0.0f;
    audible_cursor=0;
    audible_clock=0;
    next_note_requested=false;
    speech_request=0;
    speech_clock=0;
    bead_started=false;
    speech=(missa_speech){0};
}
void app_render(int32_t *lr,uint32_t n,uint32_t master_q12) {
    if (next_note_requested) {
        next_note_requested = false;
        missa_player_next_note(&player);
    }
    unsigned request = speech_request;
    const missa_recording *wanted = request ? &missa_recordings[prayer_recording(request - 1)] : NULL;
    if (wanted && !wanted->frames) wanted = NULL;
    if (live_note >= 0)
        live_increment = 440.0f * fm_exp2f((float)(live_note - 69) / 12.0f) / 44100.0f;
    float gain = (float)master_q12 / 4096.0f * 8388608.0f;
    bool ensemble = score_selection == 1 && !player.part_mode;
    bool practice = score_selection == 2 && !player.part_mode;
    float score_gain = ensemble ? 0.188f : practice ? 0.33f : 0.69f;
    for (uint32_t i = 0; i < n; ++i) {
        float target = live_note >= 0 ? 1.0f : 0.0f;
        level += (target - level) * 0.004f;
        phase += live_increment;
        if (phase >= 1.0f) phase -= 1.0f;
        for (unsigned tone = 0; tone < 3; ++tone)
            timbre_gain[tone] += ((settings.tone == tone ? 1.0f : 0.0f) - timbre_gain[tone]) * 0.004f;
        float s = timbre_gain[0] * fm_sinf(phase * 6.2831853f)
                + timbre_gain[1] * (0.45f * fm_sinf(phase * 6.2831853f) + 0.15f * fm_sinf(phase * 18.8495559f))
                + timbre_gain[2] * (4.0f * fm_fabsf(phase - 0.5f) - 1.0f);
        missa_player_step(&player);
        float poly = 0.0f;
        for (unsigned v = 0; v < MISSA_VOICES; ++v) {
            missa_voice *voice = &player.voices[v];
            if (!voice->active && voice->env < 0.0005f) {
                voice->env = 0.0f;
                continue;
            }
            float envelope_target = voice->active && !player.paused ? 1.0f : 0.0f;
            voice->env += (envelope_target - voice->env) * 0.004f;
            if (voice->increment == 0.0f)
                voice->increment = 440.0f * fm_exp2f(((float)voice->note - 69.0f) / 12.0f) / 44100.0f;
            voice->phase += voice->increment;
            if (voice->phase >= 1.0f) voice->phase -= 1.0f;
            float angle = voice->phase * 6.2831853f;
            float wave = fm_sinf(angle) * (timbre_gain[0] + 0.6f * timbre_gain[1] + timbre_gain[2]);
            if (timbre_gain[0] > 0.0005f) wave += 0.35f * timbre_gain[0] * fm_sinf(2.0f * angle);
            if (timbre_gain[1] > 0.0005f) wave += 0.22f * timbre_gain[1] * fm_sinf(3.0f * angle);
            if (timbre_gain[2] > 0.0005f) wave += 0.45f * timbre_gain[2] * fm_sinf(4.0f * angle);
            poly += wave * voice->env * ((float)voice->velocity / 127.0f);
        }
        /* Preserve the normal signal and gently limit coincident voice peaks. */
        float mix = s * level * 0.68f + poly * score_gain;
        if (wanted || speech.clip) mix += missa_speech_render(&speech, wanted, request);
        float magnitude = fm_fabsf(mix);
        if (magnitude > 0.67f) {
            float excess = magnitude - 0.67f;
            float limited = 0.67f + excess / (1.0f + excess / 0.28f);
            mix = mix < 0.0f ? -limited : limited;
        }
        int32_t sample = (int32_t)(mix * gain);
        lr[2*i]=sample;lr[2*i+1]=sample;
    }
    audible_cursor = player.playing ? player.next : 0;
    audible_clock = player.playing ? player.sample_clock : 0;
    speech_clock = speech.command == request && wanted ? speech.elapsed : 0;
}
void app_say(const char *a,const char *b) {(void)a;(void)b;redraw=1;}
static void input(void) {
    uint32_t buttons=plat_buttons(), keys;
    touch_poll();
    keys=touch_keys();
    uint32_t pressed=buttons & ~previous_buttons;
    uint32_t now = plat_ms();
    if (choosing_date) {
        int day = plat_enc(EN_K1);
        int month = plat_enc(EN_K2);
        int year = plat_enc(EN_K3);
        date_knobs(day, month, year, now);
        (void)plat_enc(EN_SELECT);
        (void)plat_enc(EN_ALGO);
        (void)plat_enc(EN_PRESET);
        (void)plat_enc(EN_K4);
        if (pressed & ((1u << B_PLAY) | (1u << B_SEL))) {
            choosing_date = false;
            settings.mode = 0;
            day_started_at = now;
            date_changed(now);
            save(false, now);
        } else if (date_pending && now - date_changed_at >= DATE_SAVE_MS) {
            save(false, now);
        }
        previous_buttons = buttons;
        plat_leds(buttons, keys);
        return;
    }

    /* Save a rollover immediately, keeping any debounce from an edit in progress. */
    while (now - day_started_at >= DAY_MS) {
        day_started_at += DAY_MS;
        date_step(1, date_pending ? date_changed_at : now - DATE_SAVE_MS);
    }

    int32_t d=plat_enc(EN_SELECT);
    unsigned old_mode = settings.mode, old_position = settings.rosary_pos;
    int32_t tempo_delta=plat_enc(EN_ALGO);
    if(tempo_delta && !player.playing) {
        int tempo=(int)player.tempo+tempo_delta*5;
        uint16_t next_tempo=(uint16_t)clamp(tempo,40,200);
        redraw |= settings.mode==2 && next_tempo!=player.tempo;
        player.tempo=next_tempo;
    }
    if(plat_enc(EN_PRESET) && !player.playing && settings.mode == 2) {
        player.part_mode=(uint8_t)((player.part_mode+1u)%part_count(score_selection));
        redraw |= settings.mode==2;
    }
    int32_t score_delta = plat_enc(EN_K1);
    if (score_delta && (settings.mode == 0 || settings.mode == MODE_LECTIO)) {
        int step = score_delta > 0 ? 1 : -1;
        while (score_delta) { date_step(step, now); score_delta -= step; }
    }
    if(score_delta && !player.playing && settings.mode == 2) {
        score_selection = (uint8_t)((score_selection + score_delta % SCORE_COUNT + SCORE_COUNT) % SCORE_COUNT);
        player.part_mode=0u;
        redraw |= settings.mode==2;
    }
    if (settings.mode == 2 && day_observance.season && !player.playing && (pressed & (1u << B_EDIT))) {
        score_selection = (uint8_t)suggested_score();
        player.part_mode = 0;
        redraw = 1;
    }
    int32_t option_delta = plat_enc(EN_K2);
#ifdef MISSA_HYMN_VERSES
    if (settings.mode == 2 && score_selection == 1 && !player.playing && option_delta) {
        int total = MISSA_HYMN_VERSES;
        hymn_verse = (unsigned)(((int)hymn_verse + option_delta % total + total) % total);
        redraw = 1;
    }
#endif
    if ((settings.mode == 1 || settings.mode == MODE_LECTIO) && option_delta) {
        unsigned count = missa_calendar_choices(settings.year, settings.month, settings.day);
        if (count > 1) {
            calendar_choice = (unsigned)((int)calendar_choice + option_delta % (int)count + (int)count) % count;
            lectio_reset();
            board_dirty = true;
        }
    }
    (void)plat_enc(EN_K3);(void)plat_enc(EN_K4);
    if (settings.mode==1 && d) { int step=d>0?1:-1;while(d){date_step(step, now);d-=step;} }
    else if (settings.mode == MODE_LECTIO) lectio_turn(d);
    else if (settings.mode == 3 && prayer_text && d) {
        prayer_page = (uint8_t)clamp((int)prayer_page + d, 0, 15);
        redraw = 1;
    } else if (settings.mode==3 && d) {
        int n=(int)settings.rosary_pos+d;
        uint8_t next_pos=(uint8_t)clamp(n,0,(int)missa_rosary_length(1)-1);
        redraw |= settings.rosary_pos!=next_pos;
        settings.rosary_pos=next_pos;
    } else if(d) {
        uint8_t next_mode=(uint8_t)clamp((int)settings.mode+d,0,MODE_COUNT-1);
        redraw |= settings.mode!=next_mode;
        settings.mode=next_mode;
    }
    if (pressed & (1u<<B_HOME)) {redraw |= settings.mode!=0;settings.mode=0;}
    if (pressed & (1u<<B_SEL)) {
        if (settings.mode == MODE_LECTIO && lectio_gospel) lectio_turn(1);
        else settings.mode = (settings.mode + 1u) % MODE_COUNT;
        redraw = 1;
    }
    if (settings.mode != old_mode) lectio_reset();
    if (settings.mode == MODE_LECTIO && (pressed & (1u << B_EDIT)) && !lectio_gospel) {
        unsigned next = (lectio_variant + 1) % 3;
        while (next && !lectio_reading(next))
            next = (next + 1) % 3;
        lectio_variant = next;
        lectio_page = lectio_last_page = 0;
        redraw = 1;
    }
    if (settings.mode == MODE_LECTIO && (pressed & (1u << B_PLAY))) {
        lectio_gospel = lectio_gospel ? 0 : missa_readings[lectio_reading(lectio_variant)].gospel;
        if (lectio_gospel) missa_gospel_decode(lectio_gospel, lectio_text);
        lectio_page = lectio_last_page = 0;
        redraw = 1;
    }
    if (pressed & (1u<<B_EDIT)) {
        if (settings.mode==1 && settings.month==11 && settings.day==2) {
            all_souls_black = !all_souls_black;
            board_dirty=true;
            redraw=1;
        } else if (settings.mode==3) {
            settings.mystery = (uint8_t)((mystery_set + 1u) % 4u + 1u);
            redraw=1;
        }
    }
    if (pressed & (1u<<B_FX)) {settings.tone=(settings.tone+1u)%3u;player.timbre=settings.tone;redraw |= settings.mode==2;}
    if (pressed & (1u<<B_PLAY) && settings.mode==2) {
        if(!player.playing) {
            missa_player_start(&player, missa_scores[score_selection].events,
                               missa_scores[score_selection].count, player.tempo,
                               missa_scores[score_selection].end);
            audible_cursor=0;
            audible_clock=0;
        }
        else player.paused=!player.paused;
        redraw=1;
    }
    if (pressed & (1u<<B_REC) && settings.mode==2 && player.playing) {missa_player_clear(&player);audible_cursor=0;redraw=1;}
    if ((pressed & (1u << B_SEQ)) && settings.mode == 2 && player.paused)
        next_note_requested = true;
    if (pressed & (1u<<B_SEQ) && settings.mode==3 && settings.rosary_pos) {settings.rosary_pos--;redraw=1;}
    if (settings.mode == 3 && (pressed & (1u << B_GLO))) {
        prayer_text = !prayer_text;
        prayer_page = 0;
        redraw = 1;
    }
    if (settings.mode == 3 && (pressed & (1u << B_ENV))) {
        settings.mystery = 0;
        redraw = 1;
    }
    if (settings.mode != old_mode) prayer_text = false;
    if (settings.mode != old_mode || settings.rosary_pos != old_position) {
        prayer_page = 0;
        bead_started = false;
        speech_request = 0;
        speech_clock = 0;
    }
    if ((pressed & (1u << B_PLAY)) && settings.mode == 3) {
        if (bead_started && settings.rosary_pos + 1u < missa_rosary_length(1))
            ++settings.rosary_pos;
        bead_started = true;
        prayer_text = true;
        prayer_page = 0;
        missa_player_clear(&player);
        speech_clock = 0;
        speech_request = settings.rosary_pos + 1u;
        redraw = 1;
    }
    if (pressed & (1u << B_SAVE)) save(true, now);
    else if (date_pending && now - date_changed_at >= DATE_SAVE_MS) save(false, now);
    mystery_set = settings.mystery ? settings.mystery - 1u :
        missa_mystery_for_weekday(missa_calendar_weekday(settings.year, settings.month, settings.day));
    if (keys!=held_keys) {
        if(keys) {for(int k=0;k<NKEYS;k++) if(keys & (1u<<k)) {live_note=53+k;break;}}
        else live_note=-1;
        held_keys=keys;
    }
    previous_buttons=buttons;
    plat_leds(buttons,keys);
}
void app_input_only(void) {input();}
#include "church_ui.h"

#ifdef APP_SPLASH
void app_splash(void)
{
    cv_begin(240, CHURCH_BOARD_ROWS, CHURCH_WALL);
    church_masonry(0, CHURCH_BOARD_ROWS, MISSA_VIOLET);
    church_rose(MISSA_VIOLET, 61);
    cv_blit(0, 0);
    cv_begin(240, CHURCH_BODY_ROWS, CHURCH_WALL);
    church_masonry(CHURCH_BOARD_ROWS, CHURCH_BODY_ROWS, MISSA_VIOLET);
    church_center(12, &FONT_L, "MISSA", CHURCH_BRASS);
    cv_blit(0, CHURCH_BOARD_ROWS);
}

#endif

void app_ui_init(void) {
    touch_on(1);
    lcd_fill(0,0,240,240,C_BLACK);
    board_dirty=true;
    redraw=1;
}

void app_frame(void) {
    static unsigned shown_cursor;
    static unsigned shown_status;
    static unsigned shown_score_frame;
    input();
    const unsigned cursor = audible_cursor;
    const unsigned status = player.playing ? (player.paused ? 2u : 1u) : 0u;
    uint32_t clock = status ? audible_clock : 0;
    unsigned whole = clock / 44100u * player.tempo * 96u;
    unsigned tick = whole / 60u + ((whole % 60u) * 44100u +
                     (clock % 44100u) * player.tempo * 96u) / 2646000u;
    unsigned score_frame = clock / 882u;
    if (settings.mode == 2 && score_frame != shown_score_frame) {
        unsigned words;
        if (score_words(&words)) redraw = 1;
    }
    shown_score_frame = score_frame;
    shown_score_tick = tick;
    uint32_t prayer_clock = speech_clock / 882u;
    if (settings.mode == 3 && prayer_text && prayer_clock != shown_speech_clock) redraw = 1;
    shown_speech_clock = prayer_clock;
    if (settings.mode==2 && (cursor!=shown_cursor || status!=shown_status)) redraw=1;
    if (board_dirty) {
        day_observance = missa_calendar_choice(settings.year, settings.month, settings.day,
                                                calendar_choice, all_souls_black);
        church_board();
        board_dirty=false;
        redraw=1;
    }
    if (!redraw) return;
    redraw=0;
    shown_cursor=cursor;
    shown_status=status;
    church_body(cursor, status);
}
