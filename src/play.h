// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include "sound.h"

// White keys are voices. Black keys choose valleys, encounters and music.
static const int8_t keys[27] = {
    0,-1,1,-2,2,-3,3,4,-4,5,-5,6,7,-6,8,-7,9,-8,10,11,-9,12,-10,13,14,-11,15
};
static int bindings[27];
static uint32_t physical, midi;
static int bank_no;

static int show_flock(void)
{
    return panel.automatic || panel.page==CHORUS_PAGE;
}

static void enter_scene(int scene)
{
    if (scene!=panel.scene) beat_index=0;
    panel.scene=scene;
    if (journey.on && chorus.custom) return;
    if (!chorus.custom) {
        // Retire the old perches on tour, letting each call finish.
        // A manual valley change keeps its usual quick fade.
        if (journey.on) chorus.count=0;
        else while (chorus.count) remove_bird(chorus.count-1);
        if (show_flock()) chorus_resize();
    }
    chorus_reset();
    if (journey.on) chorus.gap=HALF_FADE_MS*RATE/1000/BLOCK;
}

static void select_scene(int scene)
{
    journey.on=journey.mix=0;
    enter_scene(scene);
}

// Run in the panel loop so a change of flock never happens halfway
// through a frame or on the audio interrupt's time budget.
static void journey_tick(uint32_t now)
{
    uint32_t dt=now-journey.last;
    journey.last=now;
    if (!dt || (journey.on && panel.mute)) return;
    if (!journey.on) {
        // Toggling SEQ off mid-crossing settles back into the named valley.
        if (journey.mix) {
            journey.elapsed+=dt;
            journey.mix=limit(journey.mix-(int)(journey.elapsed/10),0,128);
            journey.elapsed%=10;
        }
        return;
    }
    journey.elapsed+=dt;
    if (journey.elapsed>=CYCLE_MS) {
        enter_scene((panel.scene+journey.elapsed/CYCLE_MS)%7);
        journey.elapsed%=CYCLE_MS;
        journey.arrived=1;
    }
    int distance=CYCLE_MS-journey.elapsed;
    int arriving=journey.arrived && journey.elapsed<HALF_FADE_MS;
    if (arriving) distance=journey.elapsed;
    journey.other=(panel.scene+(arriving?6:1))%7;
    // Half of a cosine on each side, meeting at equal weight.
    journey.mix=distance>=HALF_FADE_MS ? 0 :
        (32768-wave_at((distance*256/HALF_FADE_MS)<<22)+128)>>8;
}

static void sound_key(int bird)
{
    panel.selected=bird;
    if (!panel.mute) sing(bird,0,0);
}

static void toggle_human(int kind)
{
    panel.intrusion=panel.intrusion==kind ? 0 : kind;
}

enum { FX=2, EDIT=6, HOME=8, SEQ=11, PLAY_STOP=12, REC=13 };
static int return_page;

static void set_page(int page)
{
    panel.help=0;
    if (panel.page!=CHORUS_PAGE) return_page=panel.page;
    panel.page=page;
    if (page==CHORUS_PAGE) chorus_resize();
}

static void stop_transport(void)
{
    stop_sound();
    physical=midi=0;
    for (int i=0;i<27;i++) bindings[i]=-1;
}

static int key_active(int key)
{
    if (panel.mute) return 0;
    if (key>=0) {
        int b=key==15 ? panel.selected : key+15*bank_no;
        return !!(sounding & (1u<<b));
    }
    if (key>=-7) return -key-1==panel.scene;
    if (key>=-10) return -key-7==panel.intrusion;
    return panel.style!=DRONE;
}

enum { DARK, IDLE, MEMBER, ACTIVE };

static int key_state(int k)
{
    if (show_flock() && k>=0) {
        if (k==15) return bindings[26]>=0 && key_active(k) ? ACTIVE : DARK;
        if (key_active(k)) return ACTIVE;
        return seat_of(bank_no*15+k)>=0 ? MEMBER : DARK;
    }
    if (key_active(k)) return ACTIVE;
    return k>=0 && !panel.mute ? IDLE : DARK;
}

static void play_keys(uint32_t down, uint32_t edges)
{
    physical=0;
    for (int i=0;i<27;i++) {
        int k=keys[i];
        if (edges & (1u<<i)) {
            panel.help=0;
            if (panel.page==CHORUS_PAGE && k>=0 && k<15) {
                bindings[i]=-1;
                panel.selected=bank_no*15+k;
                flash=0;
                toggle_bird(panel.selected);
            } else if (k>=0) {
                int bird=k==15 ? panel.selected : bank_no*15+k;
                bindings[i]=panel.mute ? -1 : bird;
                sound_key(bird);
            } else if (k>=-7) select_scene(-k-1);
            else if (k>=-10) toggle_human(-k-7);
            else panel.style=(panel.style+1)%STYLES;
        }
        if (!(down & (1u<<i))) bindings[i]=-1;
        if (k>=0 && bindings[i]>=0 && !panel.mute) physical |= 1u<<bindings[i];
    }
    held=midi|physical;
}

static void buttons(uint32_t mask)
{
    if (mask&3) {
        bank_no=(mask>>1)&1;
        panel.selected=bank_no*15+panel.selected%15;
        flash=0;
    }
    if (mask&(1u<<FX)) set_page((panel.page+1)%PAGES);
    if (mask&(1u<<EDIT)) set_page(panel.page==CHORUS_PAGE ? return_page : CHORUS_PAGE);
    if (mask&(1u<<REC)) {
        panel.help=0;
        panel.automatic^=1;
        if (panel.automatic) set_page(CHORUS_PAGE);
        chorus_reset();
    }
    if (mask&(1u<<HOME)) panel.help^=1;
    if (mask&(1u<<SEQ)) {
        panel.help=0;
        journey.on^=1;
        journey.elapsed=journey.arrived=0;
    }
    if (mask&(1u<<PLAY_STOP)) {
        panel.help=0;
        if (panel.mute) {
            panel.mute=0;
            chorus_reset();
        } else stop_transport();
    }
    if (mask&(1u<<3)) toggle_human(2);
    if (mask&(1u<<4)) toggle_human(3);
}

static int wrap(int n, int top) { return (n%top+top)%top; }

static void knob(int id, int d)
{
    if (!d) return;
    panel.help=0;
    if (id==0) {
        panel.selected=wrap(panel.selected+d,BIRDS);
        bank_no=panel.selected/15;
        flash=0;
    } else if (id==1) panel.colour=wrap(panel.colour+d,4);
    else if (id==6) select_scene(wrap(panel.scene+d,7));
    else {
        int k=panel.page*4+id-2;
        int *v=panel.knob;
        if (k==ROOT) v[k]=wrap(v[k]+d,12);
        else if (k==MIN_MS) v[k]=limit(v[k]+10*d,50,v[MAX_MS]);
        else if (k==MAX_MS) v[k]=limit(v[k]+10*d,v[MIN_MS],990);
        else if (k==REPEATS) v[k]=limit(v[k]+d,1,4);
        else if (k==FLOCK_SIZE) {
            v[k]=limit(v[k]+d,0,VOICES);
            chorus_resize();
        } else if (k==CALL_RATE) {
            int old=v[k];
            v[k]=limit(old+d*2,0,100);
            chorus_retime(old,v[k]);
        } else {
            v[k]=limit(v[k]+d*2,0,100);
            if (k==RESPONSE && !v[k]) chorus.answer=-1;
        }
    }
}

static void midi_event(uint32_t packet)
{
    int status=(packet>>8)&240, note=(packet>>16)&127, value=(packet>>24)&127;
    if (status==176 && (note==123 || note==120)) {
        midi=0;
        if (note==120) stop_transport();
    }
    if (note>=48 && note<48+BIRDS) {
        int bird=note-48;
        if (status==144 && value && !panel.mute) {
            midi|=1u<<bird;
            sound_key(bird);
        } else if (status==128 || status==144) midi&=~(1u<<bird);
    }
    held=midi|physical;
}
