// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <stdint.h>

enum { BIRDS=30, BLOCK=64, VOICES=6, RETURNS=10, RING=16384, RATE=44100 };
typedef struct {
    const char *name;
    int offset, length;
    uint16_t step;
    int16_t first;
} Clip;
#include "bank.h"

typedef struct {
    const char *name;
    uint8_t mix[3], notes[7], room;
    uint32_t flock;
} Valley;

// The seven valleys of Attar, from the first search to the vanishing of the self.
// Field weights follow the stream, canopy and wind microphones.
enum { QUEST, LOVE, KNOWLEDGE, DETACHMENT, UNITY, WONDER, VANISHING };
#include "themes.h"

static const Valley valleys[] = {
    {"QUEST",       {14, 4,38}, {0,2,3,7,9,10,14}, 7, 0x0000ffff},
    {"LOVE",        { 4,52, 9}, {0,4,7,9,11,14,16},3, 0x3ffc5800},
    {"KNOWLEDGE",   {58,14, 0}, {0,2,5,7,9,12,14},4, 0x03403bfc},
    {"DETACHMENT",  { 0, 0,48}, {0,1,5,7,8,12,13},9, 0x00068292},
    {"UNITY",       {24,32,10}, {0,3,5,7,10,12,15},5, 0x3fffffff},
    {"WONDER",      { 6,18,34}, {0,2,4,6,7,11,14},8, 0x3f81a608},
    {"VANISHING",   { 9, 6,12}, {0,7,12,14,19,24,26},10,0x20088083}
};
static const char *const colours[] = {"SILK","REED","GLASS","CHOIR"};
enum { MUSIC, FIELD, ECHO, HUMAN, ROOT, LIGHT, TIDE, BLOOM, PULSE, RATE_KNOB, DRIFT, RANGE, MIN_MS, MAX_MS, REPEATS, TONE,
       FLOCK_SIZE, CALL_RATE, DISTANCE, RESPONSE, KNOBS };
enum { CHORUS_PAGE=FLOCK_SIZE/4, PAGES=KNOBS/4 };
typedef struct {
    int knob[KNOBS], scene, colour, selected, page, automatic, mute, help;
    int intrusion, master, style;
} Panel;
static Panel panel = {
    .knob={64,36,52,55, 2,52,47,65, 42,40,32,60, 190,480,3,68, 4,48,38,54},
    .mute=1, .help=1
};

static int limit(int x, int lo, int hi) { return x < lo ? lo : x > hi ? hi : x; }
static int16_t sine[1024];
static inline __attribute__((always_inline)) int wave_at(uint32_t phase) { return sine[phase >> 22]; }

// The sky and music read the same clock from power-on, even across STOP.
enum { CYCLE_MS=120000, HALF_FADE_MS=4000 };
// The current valley always owns at least half the view. At the centre
// of a crossing the neighbours swap places, with equal weight (128/256).
static struct {
    uint32_t last, elapsed;
    int on, arrived, other, mix;
} journey;

static int valley_mix(int here,int there)
{
    return (here<<8)+(there-here)*journey.mix;
}
// Scale to the 1024-entry wave table before dividing so the four
// quarter turns fall exactly on dawn, noon, dusk and midnight.
static uint32_t sky_phase(uint32_t t) { return ((t%CYCLE_MS)*1024/CYCLE_MS)<<22; }
static int night_at(uint32_t t) { return (32768-wave_at(sky_phase(t))+128)>>8; }
static uint32_t seed = 0x513db327u;
static uint32_t draw_lots(void)
{
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}
static int random_below(int n) { return (int)(draw_lots() % (uint32_t)n); }

typedef struct {
    int pos, value, index, prev, frac;
} Reader;

static void advance(Reader *r, const Clip *c)
{
    int pos = r->pos++;
    int b = bank[c->offset + (pos >> 1)];
    int code = (pos & 1) ? b >> 4 : b & 15;
    int step = steps[r->index];
    int d = (step >> 3) + ((code & 4) ? step : 0)
          + ((code & 2) ? step >> 1 : 0) + ((code & 1) ? step >> 2 : 0);
    r->index = limit(r->index + bump[code & 7], 0, 88);
    r->prev = r->value;
    r->value = limit(r->value + ((code & 8) ? -d : d), -32768, 32767);
}

static int sample(Reader *r, const Clip *c, int step)
{
    r->frac += step;
    if (r->frac >= 65536) {
        r->frac -= 65536;
        if (r->pos == c->length) {
            r->index = 48;
            r->value = c->first;
            r->pos = 0;
        }
        advance(r, c);
    }
    return r->prev + (((r->value - r->prev) * (r->frac >> 1)) >> 15);
}

typedef struct {
    Reader read;
    int bird, end, speed, bend, gain, pan, amp, ramp, left, right;
    int air, filter;
    uint32_t age;
    int energy, crest, swell;
    volatile uint32_t meter;
} Call;
// The return voices re-read the same ADPCM phrase, including the chosen
// syllables and pitch bend. Each has its own arrival time and air absorption.
typedef struct {
    Call voice;
    int delay, filter, tone;
} Reflection;
static Reflection reflections[RETURNS];
static Call calls[VOICES];
static int fade_l, fade_r;
static int intervals[BIRDS], reply[BIRDS], previous[BIRDS];
static uint32_t held, sounding, visited;
#define CONFERENCE ((1u<<BIRDS)-1u)
static int last_bird, flash, pressure;

static void scatter(const Call *dry)
{
    if (!panel.knob[ECHO]) return;
    int arrival=0, sign=dry->pan>0 ? -1 : 1;
    int gain=dry->gain;
    for (int i=0;i<panel.knob[REPEATS];i++) {
        int low=panel.knob[MIN_MS], high=panel.knob[MAX_MS];
        int ms=low+random_below(high-low+1);
        arrival+=(ms*RATE+500)/1000;
        gain=gain*(i ? 48+random_below(17) : 73+random_below(17))/100;
        // Prefer first returns over faint, still-pending tails in a dense flock.
        Reflection *slot=0;
        for (int j=0;j<RETURNS;j++) {
            Reflection *r=reflections+j;
            if (!r->voice.end) {slot=r;break;}
            if (r->delay && r->voice.gain<gain && (!slot || r->voice.gain<slot->voice.gain)) slot=r;
        }
        if (!slot) break;
        slot->voice=*dry;
        slot->delay=arrival;
        slot->filter=0;
        slot->tone=limit(34+panel.knob[TONE]*2-i*18+random_below(16),24,250);
        slot->voice.pan=sign*(24+random_below(62));
        slot->voice.gain=gain;
        sign=-sign;
    }
}

static void excite(int bird, int pan);
// Manual calls keep their own hold and reply timers. A chorus bird instead
// returns to a small area around its perch each time it sings.
typedef struct {
    int bird, slot, pan, depth, tempo, rest, due;
} Perch;

static int sing(int bird, int distant, const Perch *perch)
{
    const Clip *c = clips + bird;
    Call *v = calls;
    for (int i=0; i<VOICES; ++i) {
        if (!calls[i].end) { v = calls+i; break; }
        if (calls[i].age > v->age) v = calls+i;
    }
    int first = !(visited & (1u<<bird));
    int variant = first ? 0 : (previous[bird] + 1 + random_below(3)) % 4;
    previous[bird] = variant;
    visited |= 1u<<bird;
    Cue cue = cues[bird];
    int late = variant == 1 && cue.pos;
    int short_song = variant == 2 && cue.pos;
    if (v->end) {
        // Carry the stolen voice's last level into a short fade.
        fade_l += (v->read.value*v->left)>>8;
        fade_r += (v->read.value*v->right)>>8;
    }
    *v = (Call){.end=0};
    v->bird = bird;
    v->read = late ? (Reader){cue.pos, cue.value, cue.index, cue.value, 0}
                   : (Reader){0, c->first, 48, c->first, 0};
    v->end = short_song ? cue.pos : c->length;
    int drift = first ? 0 : (variant == 1 ? -40 : variant == 2 ? 36 : 9) + random_below(23)-11;
    v->speed = c->step * (1000 + drift) / 1000;
    v->bend = first ? 0 : (random_below(33)-16);
    v->gain = distant ? 35 : first ? 93 : 68 + random_below(35);
    v->pan = distant ? (random_below(2) ? -83 : 83) : random_below(111)-55;
    v->ramp = c->step * 540 / 65536 + 1;
    int duration = (v->end - v->read.pos) * 1024 / v->speed;
    if (perch) {
        int depth=limit(panel.knob[DISTANCE]+perch->depth+random_below(9)-4,0,100);
        v->pan=(perch->pan+random_below(11)-5)*(160-depth)/160;
        v->gain=v->gain*(100-depth*3/4)/100;
        v->air=245-depth*2;
    } else if (!distant) {
        intervals[bird] = duration + 370 + random_below(1800);
        reply[bird] = (!first && random_below(4)==0) ? duration + 150 + random_below(280) : 0;
    }
    last_bird = bird;
    flash = 400;
    scatter(v);
    excite(bird, v->pan);
    return duration;
}

#include "chorus.h"

static void birds_tick(void)
{
    for (int b=0;b<BIRDS;b++) {
        if ((held & (1u<<b)) && --intervals[b]<=0) sing(b,0,0);
        if (reply[b] && !--reply[b]) sing(b,1,0);
    }
    if (panel.automatic) chorus_tick();
    sounding=0;
    for (int i=0;i<VOICES;i++)
        if (calls[i].end) sounding |= 1u<<calls[i].bird;
    if (flash) --flash;
}

// Five independent breaths. The two low strings stay put. The other three
// change pitch only at their own zero-amplitude troughs.
typedef struct {
    uint32_t phase, breath, drift;
    int step, degree, left, right, pulse, glow;
} String;
static String strings[7];
static int bloom_slot, shade, harmonic[4], gains[4], master, wet, live;
static int detune_depth;
static uint32_t beat;
static int beat_index;
static String ripple;

// In Drone the upper pulse traces the tune in slow motion.
static int glide(int v, int target, int divisor);
static void weave_tick(int night)
{
    const Theme *p=themes+panel.scene;
    uint32_t old=beat;
    int speed=19000+panel.knob[RATE_KNOB]*1220;
    beat+=(speed*(1024-night)>>10)*p->tempo;
    if (beat<old) {
        int degree=degree_at(p,SONG,beat_index);
        if (degree) {
            int note=48+panel.knob[ROOT]+valleys[panel.scene].notes[degree-1];
            if (random_below(100)<(panel.knob[RANGE]*(320-night)>>8)) note+=12;
            ripple.step=pitch[note];
            ripple.degree=random_below(117)-58;
            ripple.pulse=beat_index%p->beats ? 16000+random_below(12000) : 32768;
        }
        beat_index=(beat_index+1)%(p->beats*8);
    }
    ripple.pulse-=(ripple.pulse+359)/360;
    ripple.glow=glide(ripple.glow,ripple.pulse,24);
    int gain=ripple.glow*panel.knob[PULSE]>>16;
    ripple.left=gain*(100-ripple.degree)/100;
    ripple.right=gain*(100+ripple.degree)/100;
    detune_depth=glide(detune_depth,panel.knob[DRIFT]*32,75);
}
static Reader field[4];

static void excite(int bird, int pan)
{
    String *s = &strings[5 + (bloom_slot ^= 1)];
    int note = 48 + panel.knob[ROOT] + valleys[panel.scene].notes[(bird*3+1)%7];
    s->step = pitch[note];
    s->degree = pan;
    s->pulse = 32768;
}

static void start_sound(void)
{
    // Mirror one quadrant at boot to keep the full-speed audio and drawing
    // lookup while leaving room in flash for the animated portraits.
    for (int i=0;i<256;i++) {
        sine[i]=quarter_sine[i];
        sine[256+i]=quarter_sine[256-i];
        sine[512+i]=-quarter_sine[i];
        sine[768+i]=-quarter_sine[256-i];
    }
    for (int i=0;i<4;i++) {
        int a = clips[30+i].first;
        field[i] = (Reader){0,a,48,a,0};
    }
    for (int i=0;i<5;i++) {
        strings[i].breath = (uint32_t)i * 912173387u;
        strings[i].drift = draw_lots();
        strings[i].degree = i;
    }
}

static int glide(int v, int target, int divisor)
{
    int d = target-v;
    return v + (d ? (d > 0 ? 1 : -1) + d/divisor : 0);
}

#include "melody.h"

static void music_tick(uint32_t t)
{
    const Valley *val = valleys+panel.scene;
    int tide = panel.knob[TIDE];
    int root = 36 + panel.knob[ROOT];
    int night=night_at(t);
    weave_tick(night);
    int light = panel.knob[LIGHT];
    int shimmer = wave_at(strings[2].drift) * themes[panel.scene].colour >> 15;
    light = limit(light + light*shimmer/100,0,100);
    light=light*(512-night)>>9;
    static const uint8_t spectrum[][4] = {{36,9,0,0},{22,38,7,0},{0,13,4,30},{43,26,18,6}};
    for (int j=0;j<4;j++)
        harmonic[j] = glide(harmonic[j], spectrum[panel.colour][j]*light, 160);
    shade = glide(shade, panel.knob[MUSIC]*64, 40);
    melody_tick(night);
    int pulse=(4096-score.blend)*(256-journey.mix*2)>>8;
    ripple.left=ripple.left*pulse>>12;
    ripple.right=ripple.right*pulse>>12;
    for (int i=0;i<5;i++) {
        String *s = strings+i;
        uint32_t old = s->breath;
        s->breath += (uint32_t)(760 + tide*45)*(43 + 17*i);
        s->drift += 288717u + 47813u*i;
        if (old > s->breath) s->degree = random_below(7);
        int spread=panel.knob[RANGE];
        int octave=i==4 && spread>=40 ? 12 : i==2 && spread>=80 ? -12 : 0;
        int note = root + (i<2 ? i*7 : 12 + val->notes[s->degree] + octave);
        int desired = pitch[note];
        if (!s->step || (i>=2 && old>s->breath)) s->step = desired;
        s->step = glide(s->step,desired,480);
        int rise = (32767 - wave_at(s->breath+0x40000000u)) >> 9;
        int volume = i<2 ? 74 - 17*i + rise/4 : (rise*(9-i))>>4;
        // Carry the shared root and fifth through the crossing. Retune
        // the upper strings under cover of their own fade.
        if (i>=2) {
            volume=volume*(256-journey.mix*2)>>8;
            if (journey.mix==128) s->step=desired;
        }
        volume=volume*(8192-score.blend)>>13;
        int pan = (wave_at(s->drift)>>10) + (i%2 ? -14 : 14);
        s->left = volume*(100-pan)/100;
        s->right = volume*(100+pan)/100;
    }
    for (int i=5;i<7;i++) {
        String *s = strings+i;
        s->pulse -= (s->pulse+1799)/1800;
        s->glow = glide(s->glow,s->pulse,85);
        int level = (s->glow*panel.knob[BLOOM])>>16;
        s->left = level*(100-s->degree)/100;
        s->right = level*(100+s->degree)/100;
    }
    // These swells are deliberately out of sync with the field loops.
    for (int i=0;i<3;i++) {
        int wind = 100 + (wave_at(strings[i+1].drift)>>10);
        int field_mix=valley_mix(val->mix[i],valleys[journey.other].mix[i]);
        gains[i] = glide(gains[i],field_mix*panel.knob[FIELD]*wind/25600,310);
    }
    gains[3] = glide(gains[3],panel.intrusion==3 ? 112*panel.knob[HUMAN] : 0,300);
    master = glide(master,panel.master,15);
    wet = glide(wet,panel.knob[ECHO]*64,90);
    live = glide(live,4096,30);
}

static void drone(int *l, int *r)
{
    int a=0,b=0;
    for (int i=0;i<7;i++) {
        String *s = strings+i;
        int detune = (wave_at(s->drift)*detune_depth)>>17;
        s->phase += s->step + (s->step>>17)*detune;
        uint32_t ph = s->phase;
        int x = wave_at(ph);
        if (i<5) {
            x += (wave_at(2*ph)*harmonic[0] + wave_at(3*ph)*harmonic[1]
                + wave_at(5*ph)*harmonic[2] + wave_at(7*ph)*harmonic[3]) >> 13;
        }
        a += x*s->left;
        b += x*s->right;
    }
    ripple.phase+=ripple.step;
    int chime=wave_at(ripple.phase)+(wave_at(3*ripple.phase)>>2);
    a+=chime*ripple.left;
    b+=chime*ripple.right;
    *l += ((a>>10)*shade)>>13;
    *r += ((b>>10)*shade)>>13;
}

// A passing engine changes pitch and bearing. The train adds pairs of rail
// joints and a two-note whistle. The market has its own field recording.
static int transit, travel, rush, noise_low, noise_mid, clack, horn, bearing;
static uint32_t turbine, axle, whistle;
static void human_tick(void)
{
    int want = panel.intrusion;
    if (want != transit && rush==0) { transit=want; travel=0; }
    int target=0;
    if (transit && transit<3 && transit==want) {
        if (++travel>=10800) panel.intrusion=0;
        int near = travel < 5400 ? travel : 10800-travel;
        target = (near*near/5400)*panel.knob[HUMAN]/100;
        bearing = (travel-5400)/65;
        int beat = travel % 341;
        if (!beat || beat==83) clack=8192;
        horn = glide(horn, (travel>2200 && travel<2950) || (travel>3200 && travel<4270) ? 4096 : 0, 64);
    }
    rush = glide(rush,target,60);
    pressure = glide(pressure,limit((rush>>5)+(gains[3]>>6),0,100),460);
}

static void engines(int *l, int *r)
{
    if (!rush) return;
    int n=(int)(draw_lots()>>16)-32768;
    noise_low += (n-noise_low)>>5;
    noise_mid += (n-noise_mid)>>2;
    int sound;
    if (transit==1) {
        turbine += 10200000 - bearing*21000;
        sound = noise_low*3 + (noise_mid>>1) + (wave_at(turbine)>>3)
              + (wave_at(turbine*7)>>5) + (wave_at(turbine*9)>>6);
    } else {
        axle += 6130000 - bearing*6100;
        whistle += 8550000 - bearing*11000;
        clack -= (clack+439)/440;
        int chord = wave_at(whistle*4)+wave_at(whistle*8)/2+wave_at(whistle*5)/2;
        sound = noise_low*2 + ((noise_mid*clack)>>12) + (wave_at(axle)>>3)
              + (noise_mid>>2) + ((chord*horn)>>13);
    }
    sound = (sound*rush)>>13;
    *l += (sound*(112-bearing))>>8;
    *r += (sound*(112+bearing))>>8;
}

static int16_t valley_l[RING], valley_r[RING];
static int cursor, return_l, return_r, space, history;
static int32_t last_l, last_r;

// Invalidate the delay without clearing a large buffer with interrupts masked.
static void stop_sound(void)
{
    panel.mute=1;
    chorus_reset();
    panel.intrusion=0;
    live=flash=fade_l=fade_r=0;
    sounding=held=0;
    history=return_l=return_r=0;
    pressure=transit=rush=clack=horn=gains[3]=0;
    for (int i=0;i<VOICES;i++) {
        calls[i].end=0;
        calls[i].meter=0;
    }
    for (int i=0;i<RETURNS;i++) reflections[i].voice.end=0;
    for (int i=0;i<BIRDS;i++) reply[i]=intervals[i]=0;
    for (int i=5;i<7;i++) strings[i]=(String){.phase=0};
    ripple=(String){.phase=0};
    score=(Score){.roam=0};
    beat=beat_index=0;
}
static int output(int x)
{
    // A soft knee above half scale, then Q23 for the FM-1 codec.
    int a=x<0 ? -x : x;
    if (a>16384) a=32768-268435456/a;
    return (x<0 ? -a : a)*master/16;
}

// Follow the syllables in the actual playback stream. A short peak decay
// keeps chirps visible between LCD frames. The head follows more slowly.
static void meter_call(Call *v,int sum)
{
    int mean=(sum/BLOCK)*v->amp>>7;
    v->energy+=(mean-v->energy)>>2;
    v->crest-=(v->crest+23)/24;
    if (v->energy>v->crest) v->crest=v->energy;
    v->swell+=(v->crest-v->swell)>>5;
    // Publish the bird and both levels together. An interrupt may reuse
    // this voice for a different species while the LCD is being drawn.
    v->meter=v->end ? (v->bird<<16) | ((v->crest>>7)<<8) | (v->swell>>7) : 0;
}

static void mix_call(int32_t *out, Call *v, Reflection *echo)
{
    if (!v->end) return;
    int start=0;
    if (echo) {
        if (echo->delay>=BLOCK) {echo->delay-=BLOCK;return;}
        start=echo->delay;
        echo->delay=0;
    }
    int remain=v->end-v->read.pos;
    v->amp=limit(v->amp+12,0,limit(remain*128/(v->ramp*4),0,128));
    int level=v->amp*v->gain/128;
    if (echo) level=level*wet/6400;
    v->left=level*(100-v->pan)/100;
    v->right=level*(100+v->pan)/100;
    v->age++;
    int step=v->speed+(v->speed>>8)*v->bend*(wave_at(v->age*3357789u)>>8)/1024;
    int sum=0;
    for (int j=start;j<BLOCK;j++) {
        int x=sample(&v->read,clips+v->bird,step);
        // Distance and pan change where we hear a bird, not its gesture.
        if (!echo) sum+=x<0?-x:x;
        if (v->air) {
            v->filter+=((x-v->filter)*v->air)>>8;
            x=v->filter;
        }
        if (echo) {
            echo->filter+=((x-echo->filter)*echo->tone)>>8;
            x=echo->filter;
        }
        out[2*j]+=x*v->left>>8;
        out[2*j+1]+=x*v->right>>8;
        if (v->read.pos>=v->end) {v->end=0;break;}
    }
    if (!echo) meter_call(v,sum);
}

static void render(int32_t *out,uint32_t t)
{
    for (int i=0;i<2*BLOCK;i++) out[i]=0;
    if (panel.mute) {
        // One block to reach digital silence, then no synthesis or scheduling.
        if (last_l || last_r) {
            for (int i=0;i<BLOCK;i++) {
                out[2*i]=last_l*(BLOCK-1-i)/BLOCK;
                out[2*i+1]=last_r*(BLOCK-1-i)/BLOCK;
            }
            last_l=last_r=0;
        }
        return;
    }
    birds_tick();
    music_tick(t);
    human_tick();
    space = glide(space,valley_mix(valleys[panel.scene].room,valleys[journey.other].room),260);
    for (int i=0;i<VOICES;i++) mix_call(out,calls+i,0);
    for (int i=0;i<RETURNS;i++) mix_call(out,&reflections[i].voice,reflections+i);
    if (fade_l<32 && fade_l>-32) fade_l=0;
    if (fade_r<32 && fade_r>-32) fade_r=0;
    for (int j=0;j<BLOCK;j++) {
        int l=melody[2*j],r=melody[2*j+1];
        fade_l-=fade_l/32;
        fade_r-=fade_r/32;
        drone(&l,&r);
        for (int k=0;k<4;k++) {
            if (!gains[k]) continue;
            const Clip *c=clips+30+k;
            int x=sample(field+k,c,c->step)*gains[k]>>15;
            l += k==0 ? x/2 : x;
            r += k==1 ? x/2 : x;
        }
        engines(&l,&r);
        int dl=history>=14293 ? valley_l[(cursor-14293)&(RING-1)] : 0;
        int dr=history>=16249 ? valley_r[(cursor-16249)&(RING-1)] : 0;
        int early_l=history>=3691 ? valley_l[(cursor-3691)&(RING-1)] : 0;
        int early_r=history>=4937 ? valley_r[(cursor-4937)&(RING-1)] : 0;
        return_l += (((dl*space+early_l*(3072-space))>>12)-return_l)>>1;
        return_r += (((dr*space+early_r*(3072-space))>>12)-return_r)>>1;
        valley_l[cursor]=limit(l+((return_r*wet)>>13),-32768,32767);
        valley_r[cursor]=limit(r+((return_l*wet)>>13),-32768,32767);
        cursor=(cursor+1)&(RING-1);
        if (history<RING) history++;
        l += (return_l*wet)>>13;
        r += (return_r*wet)>>13;
        // The valley delay belongs to the landscape. Do not feed the birds
        // through it again outside the player's chosen range.
        l+=out[2*j]+fade_l;
        r+=out[2*j+1]+fade_r;
        out[2*j]=output(l*live>>12);
        out[2*j+1]=output(r*live>>12);
    }
    last_l=out[2*BLOCK-2];
    last_r=out[2*BLOCK-1];
}
