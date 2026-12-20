// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

typedef struct {
    uint32_t phase,partial,step;
    int age,energy,amp,pan,gain;
} Note;
typedef struct {
    Note notes[4];
    int mix,next;
} Part;
typedef struct {
    Part part[3];
    int roam,tick,duration,position,scene,blend,duck,night;
    int cursor,history,damped[4];
} Score;
static Score score;
static int32_t melody[2*BLOCK];
enum { SECTION=20*RATE/BLOCK };
static int music_style(void)
{
    return panel.style==ROAM ? score.roam/SECTION : panel.style;
}

// Keep each ringing note on its original pitch through a change of root
// or valley. Only new attacks read the controls.
static void strike(Part *p,int style,int degree)
{
    int key=48+panel.knob[ROOT]+valleys[panel.scene].notes[(degree-1)%7];
    if (style==SONG || degree>7) key+=12;
    if (key>88) key-=12;
    int within=score.position%themes[score.scene].beats;
    int accent=!within ? 32768 : within%2 ? 22200 : 27400;
    if (within) accent=accent*(1024-score.night)>>10;
    // Soften new attacks at the pass. Notes already ringing and the
    // stereo room carry the last phrase into the next valley's downbeat.
    accent=accent*(512-3*journey.mix)>>9;
    if (style==SONG) {
        // Let the last sung note breathe into the new one.
        for (int i=0;i<4;i++) p->notes[i].energy=0;
    }
    int spread=style==SONG ? 8 : style==HARP ? 30 : 44;
    int pan=p->next%2 ? spread : -spread;
    p->notes[p->next]=(Note){.step=pitch[key],.energy=accent,.pan=pan};
    p->next=(p->next+1)%4;
}

// Phase modulation gives the pluck a bright attack and the bells a
// slowly dying, inharmonic overtone. The lead has a delayed vibrato.
static void play_note(Note *n,int style,int mix,int retire)
{
    if (!n->step) return;
    int decay=style==SONG ? 860 : style==HARP ? 270 : 910;
    int attack=style==SONG ? 37 : style==HARP ? 2 : 4;
    decay+=decay*score.night>>9;
    attack+=attack*score.night>>8;
    n->age++;
    if (retire || (style==SONG && n->age>780)) n->energy=0;
    n->energy-=(n->energy+decay-1)/decay;
    n->amp=glide(n->amp,n->energy,retire?4:attack);
    int level=(((n->amp*mix>>12)*panel.knob[PULSE]>>13)*shade)>>12;
    int trim=style==BELLS?160:style==HARP?224:192;
    level=level*(trim-score.duck)>>8;
    if (!n->energy && !level && !n->gain) { n->step=0;return; }
    uint32_t step=n->step;
    if (style==SONG)
        step+=(int)(step>>14)*((wave_at(n->age*29100000u)*limit(n->age/4,0,42))>>15);
    uint32_t overtone=style==BELLS ? (step>>8)*695 : step*(style==SONG?2:3);
    int darken=style==BELLS ? score.night/3 : score.night;
    int brightness=n->energy*((24+panel.knob[LIGHT])*(512-darken)>>9);
    int depth=brightness>>(style==SONG?9:style==HARP?8:7);
    int partial_gain=brightness>>(style==SONG?10:style==HARP?8:7);
    int gain=n->gain*BLOCK;
    for (int j=0;j<BLOCK;j++) {
        n->phase+=step;
        n->partial+=overtone;
        int overtone_sample=wave_at(n->partial);
        int x=wave_at(n->phase+overtone_sample*depth);
        x+=(overtone_sample*partial_gain)>>15;
        if (style==BELLS) x+=(wave_at(n->partial*2)*partial_gain)>>16;
        gain+=level-n->gain;
        x=x*(gain>>2)>>14;
        melody[2*j]+=x*(128-n->pan)>>7;
        melody[2*j+1]+=x*(128+n->pan)>>7;
    }
    n->gain=level;
}

// Four unequal delays and a damped, orthogonal feedback mix diffuse the
// lead into stereo. The direct birds keep their separate reflection path.
static void room(int *left,int *right,int send)
{
    static int16_t lines[4][4096];
    static const uint16_t delay[]={1151,1699,2423,3163};
    int k=score.cursor;
    for (int i=0;i<4;i++) {
        int x=score.history<delay[i]?0:lines[i][(k-delay[i])&4095];
        score.damped[i]=(x*3+score.damped[i])/4;
    }
    int a=score.damped[0],b=score.damped[1],c=score.damped[2],d=score.damped[3];
    int l=*left/4,r=*right/4;
    lines[0][k]=limit(l+(a+b+c+d)*13/32,-32768,32767);
    lines[1][k]=limit(r+(a-b+c-d)*13/32,-32768,32767);
    lines[2][k]=limit(r+(a+b-c-d)*13/32,-32768,32767);
    lines[3][k]=limit(-l+(a-b-c+d)*13/32,-32768,32767);
    *left+=((a+c-d)*send)>>13;
    *right+=((b+d-a)*send)>>13;
    score.cursor=(k+1)&4095;
    if (score.history<4096) score.history++;
}

// The selected part stays in front. A harp answers by day and bells at
// night. When either is already the lead, the sung line answers instead.
static int part_level(int style,int target,int night)
{
    if (target==DRONE) return 0;
    if (style==target) return 4096;
    int answer=night<128 ? HARP : BELLS;
    if (target==answer) answer=SONG;
    if (style!=answer) return 0;
    int strength=night<128 ? 128-night : night-128;
    return strength*(answer==BELLS?16:12);
}

static void melody_tick(int night)
{
    for (int j=0;j<2*BLOCK;j++) melody[j]=0;
    if (panel.style==ROAM) score.roam=(score.roam+1)%(4*SECTION);
    else score.roam=0;
    int target=music_style();
    if (target==DRONE && !score.blend) return;
    // Give foreground calls room, with a fast dip and a slower recovery.
    int peak=0;
    for (int i=0;i<VOICES;i++)
        if (calls[i].end && calls[i].crest>peak) peak=calls[i].crest;
    score.duck=glide(score.duck,limit(peak>>7,0,72),peak>2000?24:220);
    // Latch the rate on the beat. Even a large encoder move leaves time
    // to fade the oldest note before its slot is needed again.
    score.night=night;
    if (!score.tick) {
        if (panel.scene!=score.scene) {
            score.scene=panel.scene;
            score.position=0;
        }
        score.duration=((30*RATE/BLOCK)*(240+night/3)>>8)/(48+panel.knob[RATE_KNOB]);
    }
    const Theme *theme=themes+score.scene;
    score.blend=0;
    for (int style=SONG;style<=BELLS;style++) {
        Part *p=score.part+style-1;
        int level=part_level(style,target,night);
        if (!p->mix && !level) continue;
        // PLAY already fades up the whole instrument. Keep the opening
        // note intact and reserve the longer crossfade for live changes.
        p->mix=live ? glide(p->mix,level,650) : level;
        if (!p->mix) { *p=(Part){.mix=0};continue; }
        score.blend+=p->mix;
        if (!score.tick) {
            int degree=degree_at(theme,style,score.position);
            if (degree) strike(p,style,degree);
        }
        // The next beat might bring a new valley, even during a rest.
        for (int i=0;i<4;i++)
            play_note(p->notes+i,style,p->mix,
                      i==p->next && score.tick>=score.duration-36);
    }
    score.blend=limit(score.blend,0,4096);
    if (!score.blend) {
        score=(Score){.roam=score.roam};
        return;
    }
    int send=wet*limit(score.blend,0,256)>>8;
    for (int j=0;j<2*BLOCK;j+=2) room(melody+j,melody+j+1,send);
    if (++score.tick>=score.duration) {
        score.tick=0;
        score.position=(score.position+1)%(8*theme->beats);
    }
}
