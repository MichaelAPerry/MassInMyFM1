/* SPDX-License-Identifier: MIT
 * Bounded polyphonic event sequencer. Score ticks are 1/96 quarter notes.
 * All note events are processed on the audio thread, no allocation or I/O.
 */
#pragma once
#include <stdint.h>
#define MISSA_VOICES 8
typedef struct { uint16_t tick; uint8_t note, velocity, on, part; } missa_event;
typedef struct {uint8_t note, part, velocity, active; float phase, env, increment;} missa_voice;
typedef struct {
    missa_voice voices[MISSA_VOICES];
    const missa_event *events;
    uint16_t count, next, tempo, score_end;
    uint32_t sample_clock, sample_at_event, sample_at_end;
    uint8_t playing, paused, timbre, part_mode;
} missa_player;
static void missa_player_clear(missa_player *p) {
    for (unsigned i = 0; i < MISSA_VOICES; ++i) p->voices[i].active = 0;
    p->playing=0;p->paused=0;p->next=0;p->sample_clock=0;p->sample_at_event=0;
}
/* Split the quotient before multiplying so all intermediates fit in 32 bits. */
static uint32_t missa_tick_sample(uint16_t tick,uint16_t bpm) {
    uint32_t divisor = 96u * (bpm ? bpm : 96u);
    uint32_t remainder = 2646000u % divisor;
    if (remainder <= 65535u)
        return tick * (2646000u / divisor) + tick * remainder / divisor;
    uint32_t whole = 0, partial = 0;
    for (unsigned bit = 16; bit-- > 0;) {
        partial = 2u * partial + ((tick >> bit) & 1u) * remainder;
        whole = 2u * whole + partial / divisor;
        partial %= divisor;
    }
    return tick * (2646000u / divisor) + whole;
}
static void missa_player_start(missa_player *p,const missa_event *ev,uint16_t count,uint16_t bpm,uint16_t end) {
    missa_player_clear(p);
    p->events=ev;p->count=count;p->tempo=bpm?bpm:96;p->score_end=end;
    p->sample_at_event = count && ev ? missa_tick_sample(ev[0].tick, p->tempo) : 0;
    p->sample_at_end = missa_tick_sample(end, p->tempo);
    p->playing=(uint8_t)(ev!=0 && count!=0 && end!=0);
}
static void missa_player_note(missa_player *p,uint8_t note,uint8_t vel,uint8_t part,uint8_t on) {
    uint32_t i;
    if(!on || !vel) {
        for(i=0;i<MISSA_VOICES;i++)
            if(p->voices[i].active && p->voices[i].note==note && p->voices[i].part==part) {
                p->voices[i].active=0;return;
            }
        return;
    }
    for(i=0;i<MISSA_VOICES;i++)if(!p->voices[i].active && p->voices[i].env == 0.0f)break;
    if (i == MISSA_VOICES)
        for (i = 0; i < MISSA_VOICES; ++i) if (!p->voices[i].active) break;
    if(i==MISSA_VOICES)i=0; /* deterministic steal, release old note */
    p->voices[i]=(missa_voice){note,part,vel,1,0.0f,0.0f,0.0f};
}
static void missa_player_step(missa_player *p) {
    if(!p->playing || p->paused)return;
    while(p->next<p->count && p->sample_at_event<=p->sample_clock) {
        const missa_event *e=&p->events[p->next++];
        if(p->part_mode==0u || e->part+1u==p->part_mode)
            missa_player_note(p,e->note,e->velocity,e->part,e->on);
        if (p->next < p->count) p->sample_at_event = missa_tick_sample(p->events[p->next].tick, p->tempo);
    }
    if(p->next==p->count && p->sample_clock>=p->sample_at_end) {
        missa_player_clear(p);return;
    }
    p->sample_clock++;
}

static inline void missa_player_next_note(missa_player *p)
{
    if (!p->playing || !p->paused) return;
    for (unsigned i = p->next; i < p->count; ++i) {
        const missa_event *event = &p->events[i];
        if (!event->on || (p->part_mode && event->part + 1u != p->part_mode)) continue;
        p->sample_clock = missa_tick_sample(event->tick, p->tempo);
        p->paused = 0;
        missa_player_step(p);
        p->paused = 1;
        return;
    }
}
