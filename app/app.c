/* SPDX-License-Identifier: MIT
 * MISSA musical prayerbook for fm1-base.
 * This source uses the platform's unity-build graphical API.
 */
#include <stdint.h>
#include <string.h>
#include "fastmath.h"
#include "calendar.h"
#include "rosary_steps.h"
#include "music_engine.h"
#include "salve_regina_score.h"
#include "holy_god_score.h"
#define MISSA_MAGIC 0x4153534Du
typedef struct {
    uint32_t magic;
    uint16_t year;
    uint8_t month, day, mode, rosary_pos, tone;
} missa_settings_t;
static missa_settings_t settings;
static uint32_t previous_buttons;
static uint8_t redraw;
static float phase, level;
static missa_player player;
static uint8_t score_selection;
/* Engineering test sequence: C-major arpeggio and simultaneous triad, NOT sacred repertoire. */
static const missa_event test_score[] = {
    {0,60,100,1,0},{96,60,0,0,0},{96,64,100,1,0},{192,64,0,0,0},
    {192,67,100,1,0},{288,67,0,0,0},{288,60,92,1,0},{288,64,92,1,1},
    {288,67,92,1,2},{480,60,0,0,0},{480,64,0,0,1},{480,67,0,0,2}
};
static int32_t live_note = -1;
static uint32_t held_keys;
static uint8_t mystery_set;
static bool board_dirty;
static bool all_souls_black;
static missa_observance day_observance;
/* Audio publishes the number of dispatched events once per block. The UI
 * derives note highlights from the immutable score, without reading voices. */
static volatile uint32_t audible_cursor;

static void date_step(int dir) {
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
    board_dirty=true;
    redraw=1;
}

static const struct {
    const missa_event *events;
    uint16_t count, end;
    const char *title, *source;
} missa_scores[] = {
    {missa_salve_regina, MISSA_SALVE_COUNT, MISSA_SALVE_END,
     "Salve Regina", "Simple tone / GregoBase"},
    {missa_holy_god, MISSA_HOLY_GOD_COUNT, MISSA_HOLY_GOD_END,
     "Holy God, We Praise Thy Name", "Grosser Gott / 1869"},
    {test_score, sizeof test_score / sizeof *test_score, 480,
     "Arpeggio and chord", "Practice exercise"},
};

static void save(void) { (void)plat_store_save(OBJ_SETTINGS,&settings,sizeof settings); }
void app_init(void) {
    if (plat_store_load(OBJ_SETTINGS,&settings,sizeof settings)!=(int)sizeof settings ||
        settings.magic!=MISSA_MAGIC || settings.year<1900 || settings.year>2199 ||
        settings.month<1 || settings.month>12 || settings.day<1 ||
        settings.day>missa_days_in_month(settings.year,settings.month) || settings.mode>3 || settings.tone>2) {
        settings=(missa_settings_t){MISSA_MAGIC,2026,11,2,0,0,0};
    }
    if (settings.rosary_pos >= missa_rosary_length(1)) settings.rosary_pos = 0;
    player.tempo=100u;
    player.timbre=settings.tone;
}
void app_panic(void) {
    live_note=-1;
    level=0.0f;
    missa_player_clear(&player);
    audible_cursor=0;
}
void app_render(int32_t *lr,uint32_t n,uint32_t master_q12) {
    float inc=live_note>=0 ? 440.0f*fm_exp2f((float)(live_note-69)/12.0f)/44100.0f : 0.0f;
    float gain=(float)master_q12/4096.0f*2600000.0f;
    for(uint32_t i=0;i<n;i++) {
        float target=live_note>=0 ? 1.0f : 0.0f;
        level+=(target-level)*0.002f;
        phase+=inc;
        if(phase>=1.0f)phase-=1.0f;
        float s = settings.tone==0 ? fm_sinf(phase*6.2831853f) :
                  settings.tone==1 ? (phase<0.5f?1.0f:-1.0f)*0.45f :
                  4.0f*fm_fabsf(phase-0.5f)-1.0f;
        missa_player_step(&player);
        float poly=0.0f;
        for(uint32_t v=0;v<MISSA_VOICES;v++) {
            missa_voice *q=&player.voices[v];
            if(!q->active)continue;
            float hz=440.0f*fm_exp2f(((float)q->note-69.0f)/12.0f);
            q->phase+=hz/44100.0f;
            if(q->phase>=1.0f)q->phase-=1.0f;
            float p0=q->phase;
            float v0=player.timbre==0 ? fm_sinf(p0*6.2831853f)+0.35f*fm_sinf(p0*12.5663706f) :
                     player.timbre==1 ? 0.6f*fm_sinf(p0*6.2831853f)+0.22f*fm_sinf(p0*18.8495559f) :
                     fm_sinf(p0*6.2831853f)+0.45f*fm_sinf(p0*25.1327412f);
            poly+=v0*((float)q->velocity/127.0f);
        }
        int32_t sample=(int32_t)((s*level+poly*0.12f)*gain);
        lr[2*i]=sample;lr[2*i+1]=sample;
    }
    audible_cursor = player.playing ? player.next : 0;
}
void app_say(const char *a,const char *b) {(void)a;(void)b;redraw=1;}
static void input(void) {
    uint32_t buttons=plat_buttons(), keys;
    touch_poll();
    keys=touch_keys();
    uint32_t pressed=buttons & ~previous_buttons;
    int32_t d=plat_enc(EN_SELECT);
    int32_t tempo_delta=plat_enc(EN_ALGO);
    if(tempo_delta && !player.playing) {
        int tempo=(int)player.tempo+tempo_delta*5;
        uint16_t next_tempo=(uint16_t)clamp(tempo,40,200);
        redraw |= settings.mode==2 && next_tempo!=player.tempo;
        player.tempo=next_tempo;
    }
    if(plat_enc(EN_PRESET) && !player.playing) {
        player.part_mode=(uint8_t)((player.part_mode+1u)%(score_selection==1u?5u:2u));
        redraw |= settings.mode==2 && score_selection!=0;
    }
    if(plat_enc(EN_K1) && !player.playing) {
        score_selection=(uint8_t)((score_selection+1u)%3u);
        player.part_mode=0u;
        redraw |= settings.mode==2;
    }
    (void)plat_enc(EN_K2);(void)plat_enc(EN_K3);(void)plat_enc(EN_K4);
    if (settings.mode==1 && d) { int step=d>0?1:-1;while(d){date_step(step);d-=step;} }
    else if (settings.mode==3 && d) {
        int n=(int)settings.rosary_pos+d;
        uint8_t next_pos=(uint8_t)clamp(n,0,(int)missa_rosary_length(1)-1);
        redraw |= settings.rosary_pos!=next_pos;
        settings.rosary_pos=next_pos;
    } else if(d) {
        uint8_t next_mode=(uint8_t)clamp((int)settings.mode+d,0,3);
        redraw |= settings.mode!=next_mode;
        settings.mode=next_mode;
    }
    if (pressed & (1u<<B_HOME)) {redraw |= settings.mode!=0;settings.mode=0;}
    if (pressed & (1u<<B_SEL)) {settings.mode=(settings.mode+1u)%4u;redraw=1;}
    if (pressed & (1u<<B_EDIT)) {
        if (settings.mode==1 && settings.month==11 && settings.day==2) {
            all_souls_black = !all_souls_black;
            board_dirty=true;
            redraw=1;
        } else if (settings.mode==3) {
            mystery_set=(mystery_set+1u)%4u;
            redraw=1;
        }
    }
    if (pressed & (1u<<B_PLAY) && settings.mode==3 && settings.rosary_pos+1u<missa_rosary_length(1)) {settings.rosary_pos++;redraw=1;}
    if (pressed & (1u<<B_OCTDN)) date_step(-1);
    if (pressed & (1u<<B_OCTUP)) date_step(1);
    if (pressed & (1u<<B_SAVE)) save();
    if (pressed & (1u<<B_FX)) {settings.tone=(settings.tone+1u)%3u;player.timbre=settings.tone;redraw |= settings.mode==2;}
    if (pressed & (1u<<B_PLAY) && settings.mode==2) {
        if(!player.playing) {
            missa_player_start(&player, missa_scores[score_selection].events,
                               missa_scores[score_selection].count, player.tempo,
                               missa_scores[score_selection].end);
            audible_cursor=0;
        }
        else player.paused=!player.paused;
        redraw=1;
    }
    if (pressed & (1u<<B_REC) && settings.mode==2 && player.playing) {missa_player_clear(&player);audible_cursor=0;redraw=1;}
    if (pressed & (1u<<B_SEQ) && settings.mode==3 && settings.rosary_pos) {settings.rosary_pos--;redraw=1;}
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

void app_ui_init(void) {
    touch_on(1);
    lcd_fill(0,0,240,240,C_BLACK);
    board_dirty=true;
    redraw=1;
}

void app_frame(void) {
    static unsigned shown_cursor;
    static unsigned shown_status;
    input();
    const unsigned cursor = audible_cursor;
    const unsigned status = player.playing ? (player.paused ? 2u : 1u) : 0u;
    if (settings.mode==2 && (cursor!=shown_cursor || status!=shown_status)) redraw=1;
    if (board_dirty) {
        day_observance = missa_calendar(settings.year, settings.month, settings.day,
                                        false, all_souls_black);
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
