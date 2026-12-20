// SPDX-License-Identifier: AGPL-3.0-only
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "display.h"

static int32_t block[2*BLOCK];
static uint64_t samples;
static int peak;
static void process(void)
{
    uint32_t now=(uint32_t)(samples*1000/RATE);
    journey_tick(now);
    render(block,now);
    samples+=BLOCK;
    for (int i=0;i<2*BLOCK;i++) {
        assert(block[i]>=-8388608 && block[i]<=8388607);
        if (abs(block[i])>peak) peak=abs(block[i]);
    }
}

static void pixel(FILE *f,uint16_t c)
{
    fputc((c>>11)*255/31,f);
    fputc(((c>>5)&63)*255/63,f);
    fputc((c&31)*255/31,f);
}

static void save_frame(int id)
{
    char path[64];
    snprintf(path,sizeof path,"build/lcd%02d.rgb",id);
    FILE *f=fopen(path,"wb");
    assert(f);
    for (int i=0;i<240*240;i++) pixel(f,screen[i]);
    fclose(f);
}

// Two views of the lake meet in the middle of the README panorama.
static void cover(void)
{
    static uint16_t left[134][201];
    Light evening={twilight[1],141,66,PAPER,0,12};
    horizon(&evening.colour);
    lake(1,8700,&evening,0);
    shore(0,0);
    for (int i=0;i<23;i++) rect((i*73)%200,4+(i*29+i*i)%13,1,1,tint(PAPER,INK,i%20));
    for (int i=0;i<7;i++) {
        int x=78+i*11,y=75-i*2+(i%3)*3;
        for (int d=-1;d<=1;d+=2) stroke(x,y,x+3*d,y-1-i%2,INK);
    }
    rect(0,150,240,11,INK);
    title(60,150,"SIMURGH",7,3,PAPER);
    for (int y=0;y<11;y++) for (int x=0;x<120;x++)
        if (screen[(150+y)*240+x]==PAPER) rect(2*x-16,21+y*2,2,2,PAPER);
    centre(104,51,"FM-1  /  THIRTY BIRDS",1,PAPER);
    star(21,32,3,GOLD);
    star(187,32,3,GOLD);
    for (int y=0;y<134;y++) for (int x=0;x<=200;x++) left[y][x]=screen[240*y+x];
    horizon(&evening.colour);
    sky(1,0,&evening);
    lake(1,0,&evening,1);
    shore(1,0);
    portrait(KINGFISHER,(Song){4,3},0,&evening);
    FILE *f=fopen("build/cover.rgb","wb");
    assert(f);
    for (int y=0;y<134;y++) {
        for (int x=0;x<=200;x++) pixel(f,left[y][x]);
        for (int x=200;x>=0;x--) pixel(f,screen[y*240+x]);
    }
    fclose(f);
}

static void record_blocks(FILE *f,int blocks)
{
    for (int i=0;i<blocks;i++) {
        process();
        for (int j=0;j<2*BLOCK;j++) {
            int x=block[j]>>8;
            fputc(x&255,f);
            fputc((x>>8)&255,f);
        }
    }
}

static void record(FILE *f,int ms) { record_blocks(f,ms*441/640); }

static void style_key(void)
{
    play_keys(1u<<25,1u<<25);
    play_keys(0,0);
}

// Use one scale throughout so the changes in phrasing and colour are audible.
static void styles_preview(void)
{
    FILE *f=fopen("build/styles.pcm","wb");
    assert(f);
    panel.knob[FIELD]=16;
    buttons(1u<<PLAY_STOP);
    record(f,5000);
    for (int i=SONG;i<=BELLS;i++) {
        style_key();
        record(f,12000);
    }
    style_key();
    record(f,5500);
    buttons(1u<<PLAY_STOP);
    record(f,200);
    fclose(f);
}

// Capture each real LCD frame with the audio rendered up to its timestamp.
// Round the cumulative sample count so video and audio stay within one block.
static void capture(FILE *f,int frame,uint32_t t)
{
    paint(t);
    for (int p=0;p<240*240;p++) pixel(stdout,screen[p]);
    int stride=FRAME_MS*RATE/1000;
    record_blocks(f,(frame+1)*stride/BLOCK-frame*stride/BLOCK);
}

// Compare the same phrase either side of noon and midnight, or follow
// one uninterrupted sunrise-to-sunrise cycle. Only the excerpts seek time.
static void theme_movie(int compare)
{
    static const int birds[]={LOON,HERMIT,CRANE,JAY,NUTHATCH,HUMMINGBIRD,RAVEN};
    FILE *f=fopen(compare?"build/themes.pcm":"build/day-night.pcm","wb");
    assert(f);
    style_key();
    panel.knob[FIELD]=12;
    int frames=compare?90:(CYCLE_MS+FRAME_MS-1)/FRAME_MS;
    for (int clip=0;clip<(compare?14:1);clip++) {
        int scene=clip/2;
        uint32_t start=compare?(1+2*(clip%2))*CYCLE_MS/4-frames*FRAME_MS/2:0;
        samples=(uint64_t)start*RATE/1000;
        select_scene(scene);
        panel.selected=birds[scene];
        bank_no=panel.selected/15;
        buttons(1u<<PLAY_STOP);
        for (int i=0;i<frames;i++) {
            panel.master=4095*limit(frames-i-1,0,6)/6;
            capture(f,i,start+i*FRAME_MS);
        }
        buttons(1u<<PLAY_STOP);
    }
    fclose(f);
}

// The full tour follows the real transport from power-on. The short reel
// starts SEQ at seven different times of day and keeps only the crossings.
static void journey_movie(int excerpts)
{
    static const int birds[]={LOON,HUMMINGBIRD,WOODPECKER,JAY,CRANE,RAVEN,KINGFISHER};
    static const int start[]={8,30,50,64,88,105,0};
    FILE *f=fopen(excerpts?"build/crossings.pcm":"build/journey.pcm","wb");
    assert(f);
    style_key();
    panel.knob[FIELD]=18;
    if (!excerpts) {
        panel.knob[FLOCK_SIZE]=2;
        panel.knob[CALL_RATE]=18;
        buttons(1u<<REC);
        buttons(1u<<EDIT);
    }
    enum { HALF=70 };
    for (int v=0;v<(excerpts?7:1);v++) {
        if (excerpts) {
            select_scene(v);
            knob(0,birds[v]-panel.selected);
            samples=(uint64_t)start[v]*RATE;
            journey_tick(samples*1000/RATE);
        }
        buttons((1u<<SEQ)|(1u<<PLAY_STOP));
        if (excerpts) {
            uint64_t first=samples+(uint64_t)(CYCLE_MS-HALF*FRAME_MS)*RATE/1000;
            while (samples<first) process();
        }
        int frames=excerpts?2*HALF:7*CYCLE_MS/FRAME_MS+HALF;
        for (int i=0;i<frames;i++) {
            int fade=limit(frames-i-1,0,5);
            if (excerpts && i<fade) fade=i;
            panel.master=4095*fade/5;
            capture(f,i,samples*1000/RATE);
        }
        assert(panel.scene==(excerpts?(v+1)%7:QUEST) && !journey.mix);
        buttons(1u<<PLAY_STOP);
    }
    fclose(f);
}

static void performance(void)
{
    FILE *f=fopen("build/performance.pcm","wb");
    assert(f);
    int frames=0;
    for (int i=0;i<ROAM;i++) style_key();
    panel.knob[FIELD]=17;
    panel.knob[ECHO]=25;
    buttons(1u<<PLAY_STOP);
    for (int b=0;b<BIRDS;b++) {
        panel.selected=b;
        bank_no=b/15;
        select_scene(b*7/BIRDS);
        int tail=6;
        for (int i=0;i<4 || sounding || tail;i++) {
            if (i==3) sound_key(b);
            if (i>=4 && !sounding) {
                --tail;
                if (b==BIRDS-1 && tail==2) buttons(1u<<PLAY_STOP);
            }
            capture(f,frames,frames*FRAME_MS);
            frames++;
        }
    }
    fclose(f);
}

static void preview(void)
{
    paint(0);
    save_frame(30);
    cover();
    buttons(1u<<PLAY_STOP);
    for (int i=0;i<30;i++) {
        panel.selected=i;
        bank_no=i/15;
        panel.scene=i%7;
        paint(i*1530);
        save_frame(i);
    }
    for (int i=0;i<BIRDS;i++) {
        panel.selected=i;
        bank_no=i/15;
        panel.scene=i%7;
        paint(3*CYCLE_MS/4);
        save_frame(40+i);
    }
    for (int v=0;v<7;v++) {
        static const int bird[]={LOON,HERMIT,CRANE,JAY,NUTHATCH,HUMMINGBIRD,RAVEN};
        panel.scene=v;
        panel.selected=bird[v];
        bank_no=panel.selected/15;
        for (int j=0;j<4;j++) {
            paint(j*CYCLE_MS/4+6000);
            save_frame(70+4*v+j);
        }
        // Compare silhouettes at the same hour, without perches or birds.
        for (int j=0;j<2;j++) {
            uint32_t t=j?3*CYCLE_MS/4:3*CYCLE_MS/8;
            Light l=light_at(v,t);
            landscape(v,t,&l);
            centre(120,9,valleys[v].name,1,PAPER);
            save_frame(100+2*v+j);
        }
    }
    panel.selected=HERMIT;
    panel.scene=1;
    bank_no=1;
    visited=CONFERENCE;
    paint(736);
    save_frame(31);
    visited=0;
    for (int i=0;i<PAGES-1;i++) {
        buttons(1u<<FX);
        paint(0);
        save_frame(32+i);
    }
    buttons(1u<<FX);
    bank_no=0;
    panel.scene=0;
    FILE *f=fopen("build/flight.pcm","wb");
    assert(f);
    record(f,3100);
    sound_key(0);
    record(f,4100);
    sound_key(1);
    record(f,3200);
    select_scene(1);
    knob(1,3);
    sound_key(29);
    record(f,3000);
    sound_key(20);
    record(f,2600);
    select_scene(2);
    knob(1,-1);
    sound_key(3);
    record(f,3100);
    play_keys(1u<<2,1u<<2);
    record(f,11500);
    play_keys(0,0);
    toggle_human(2);
    select_scene(5);
    record(f,3400);
    sound_key(15);
    record(f,12100);
    select_scene(6);
    knob(1,2);
    sound_key(0);
    record(f,4800);
    sound_key(29);
    record(f,5300);
    buttons(1u<<PLAY_STOP);
    record(f,500);
    fclose(f);

    f=fopen("build/valleys.pcm","wb");
    assert(f);
    buttons(1u<<PLAY_STOP);
    panel.knob[FIELD]=0;
    panel.knob[MUSIC]=87;
    panel.knob[TIDE]=77;
    panel.knob[ECHO]=62;
    for (int i=0;i<7;i++) {
        select_scene(i);
        panel.colour=i%4;
        record(f,11500);
    }
    buttons(1u<<PLAY_STOP);
    record(f,600);
    fclose(f);

    f=fopen("build/echoes.pcm","wb");
    assert(f);
    panel.knob[MUSIC]=0;
    panel.knob[ECHO]=82;
    buttons(1u<<PLAY_STOP);
    // Let the previous study's mixer and delay settle before the isolated calls.
    for (int i=0;i<3000;i++) process();
    record(f,600);
    for (int i=0;i<4;i++) {
        sound_key(21);
        record(f,2600);
    }
    sound_key(3);
    record(f,3900);
    sound_key(15);
    record(f,4700);
    buttons(1u<<PLAY_STOP);
    record(f,200);
    fclose(f);

    f=fopen("build/chorus.pcm","wb");
    assert(f);
    select_scene(1);
    panel.knob[FIELD]=30;
    panel.knob[MUSIC]=39;
    panel.knob[TIDE]=47;
    panel.knob[ECHO]=40;
    panel.colour=0;
    seed=33007;
    buttons(1u<<REC);
    knob(0,chorus.seats[0].bird-panel.selected);
    paint(0);
    save_frame(36);
    buttons(1u<<PLAY_STOP);
    record(f,250);
    paint(45000);
    save_frame(35);
    record(f,17750);
    knob(2,2);
    knob(3,18);
    knob(4,-13);
    knob(5,20);
    record(f,17500);
    knob(2,-4);
    knob(3,-21);
    knob(4,36);
    knob(5,-47);
    record(f,15000);
    buttons(1u<<PLAY_STOP);
    record(f,300);
    fclose(f);
}

static void silence(int duration)
{
    for (int i=0;i<duration;i++) {
        process();
        for (int j=0;j<2*BLOCK;j++) assert(!block[j]);
    }
}

static void transport_test(void)
{
    assert(panel.mute && panel.help);
    paint(0);
    assert(screen[218*240+8]==GOLD);
    silence(100);
    play_keys(1,1);
    play_keys(1,1u<<1);
    midi_event(0x7f309000u);
    knob(6,1);
    toggle_human(2);
    buttons(1u<<REC);
    assert(panel.mute && panel.automatic && !visited && !held);
    silence(1200);
    buttons(1u<<REC);
    buttons(1u<<FX);
    buttons(1u<<PLAY_STOP);
    play_keys(1,0);
    assert(!panel.mute && !panel.help && !held && !panel.automatic);
    paint(0);
    assert(screen[222*240+8]==MINT);
    for (int i=0;i<1000;i++) process();
    assert(peak>0 && !visited && ripple.step);
    play_keys(1,1);
    process();
    assert(key_active(0) && key_active(-9));
    buttons(1u<<PLAY_STOP);
    process();
    silence(200);
    assert(panel.mute && !held && !sounding && !history && !panel.intrusion);
    paint(0);
    assert(screen[222*240+8]==GOLD);
    for (int j=0;j<RETURNS;j++) assert(!reflections[j].voice.end);
    play_keys(0,0);
    buttons(1u<<PLAY_STOP);
    midi_event(0x0078b000u);
    assert(panel.mute);
    buttons(1u<<HOME);
    buttons(1u<<PLAY_STOP);
    assert(!panel.help && !panel.mute);
    assert(!panel.page);
}

static void echo_test(void)
{
    for (int i=0;i<3;i++) buttons(1u<<FX);
    assert(panel.page==3);
    knob(2,200);
    knob(3,-200);
    knob(4,50);
    assert(panel.knob[MIN_MS]==480 && panel.knob[MAX_MS]==480 && panel.knob[REPEATS]==4);
    sound_key(4);
    int last=0;
    for (int j=0;j<4;j++) {
        Reflection *r=reflections+j;
        assert(r->delay-last==480*RATE/1000);
        last=r->delay;
    }
    knob(2,-200);
    knob(3,200);
    assert(panel.knob[MIN_MS]==50 && panel.knob[MAX_MS]==990);
    knob(2,14);
    knob(3,-51);
    int distinct=0;
    for (int i=0;i<120;i++) {
        buttons(1u<<PLAY_STOP);
        buttons(1u<<PLAY_STOP);
        sound_key(4);
        last=0;
        for (int j=0;j<4;j++) {
            Reflection *r=reflections+j;
            int gap=r->delay-last;
            assert(gap>=RATE*190/1000 && gap<=RATE*480/1000);
            if (j) {
                assert(r->voice.pan*reflections[j-1].voice.pan<0);
                assert(r->voice.gain<reflections[j-1].voice.gain);
                if (gap!=reflections[0].delay) distinct++;
            }
            last=r->delay;
        }
    }
    assert(distinct>300);
    buttons(1u<<PLAY_STOP);
    buttons(1u<<PLAY_STOP);
    buttons(1u<<FX);
    buttons(1u<<FX);
    knob(4,-100);
    sound_key(7);
    for (int j=0;j<RETURNS;j++) assert(!reflections[j].voice.end);
    knob(4,26);
}

static int count_phrases(int rate, int answer, int depth)
{
    seed=7585;
    panel.knob[CALL_RATE]=rate;
    panel.knob[RESPONSE]=answer;
    panel.knob[DISTANCE]=depth;
    buttons(1u<<PLAY_STOP);
    int count=0, responses=0;
    for (int i=0;i<90*RATE/BLOCK;i++) {
        int pending=chorus.answer;
        process();
        for (int j=0;j<VOICES;j++) {
            Call *v=calls+j;
            if (!v->end || v->age!=1) continue;
            count++;
            assert(v->air && v->gain && v->gain<=102);
            if (!depth) assert(v->air>=209);
            if (depth==100) assert(v->air<=81);
            if (pending>=0) {
                responses++;
                assert(v->bird==chorus.seats[pending].bird && chorus.answer<0);
            }
        }
    }
    printf("90 s, rate %d, reply %d, distance %d: %d calls, %d answers.\n",
           rate,answer,depth,count,responses);
    if (answer) assert(responses>=3);
    else assert(!responses);
    buttons(1u<<PLAY_STOP);
    process();
    return count;
}

static void chorus_test(void)
{
    assert(panel.mute && !panel.automatic);
    buttons(1u<<REC);
    assert(panel.page==CHORUS_PAGE && panel.automatic);
    silence(50);
    for (int i=0;i<7;i++) {
        select_scene(i);
        knob(2,30);
        chorus_resize();
        assert(chorus.count==VOICES);
        uint32_t pool=valleys[i].flock;
        for (int n=0;n<VOICES;n++) {
            uint32_t bit=1u<<chorus.seats[n].bird;
            assert(pool & bit);
            pool &= ~bit;
        }
        Perch first=chorus.seats[0];
        chorus.answer=3;
        knob(2,1-VOICES);
        chorus_resize();
        assert(chorus.count==1 && chorus.answer<0);
        assert(first.bird==chorus.seats[0].bird && first.pan==chorus.seats[0].pan);
        invite(0,100);
        assert(chorus.answer<0);
    }
    select_scene(1);
    knob(2,3);
    assert(panel.knob[FLOCK_SIZE]==4);
    int slow=count_phrases(0,0,0);
    int fast=count_phrases(100,0,100);
    assert(fast>2*slow);
    count_phrases(65,100,50);
    assert(chorus.count==4 && chorus.answer<0);
    silence(100);
}

static void selection_test(void)
{
    assert(panel.automatic && panel.mute && panel.page==CHORUS_PAGE);
    buttons(1u<<REC);
    buttons(1u<<FX);
    assert(!panel.automatic && !panel.page);
    play_keys(0,1u<<25);
    assert(!panel.automatic);
    for (int i=0;i<PAGES;i++) {
        assert(panel.page==i && !panel.intrusion);
        buttons(1u<<FX);
    }
    buttons(1u<<FX);
    buttons(1u<<EDIT);
    assert(panel.page==CHORUS_PAGE && !panel.automatic);
    knob(2,-VOICES);
    assert(!chorus.count);
    for (int bank=0;bank<2;bank++) {
        buttons(1u<<bank);
        for (int i=0;i<27;i++) {
            int k=keys[i];
            if (k<0 || k==15) continue;
            uint32_t bit=1u<<i;
            play_keys(bit,bit);
            play_keys(bit,0);
            assert(!held && seat_of(15*bank+k)==0 && key_state(k)==MEMBER);
            assert(panel.knob[FLOCK_SIZE]==1 && key_state(15)==DARK);
            play_keys(0,0);
            play_keys(0,bit);
            assert(!chorus.count && key_state(k)==DARK);
        }
    }
    buttons(1);
    play_keys(0,1u|1u<<2);
    buttons(2);
    assert(key_state(0)==DARK && key_state(1)==DARK);
    play_keys(0,1u<<24);
    assert(key_state(14)==MEMBER && seat_of(29)==2);
    chorus.answer=2;
    buttons(1);
    play_keys(0,1u<<2);
    assert(chorus.answer==1 && seat_of(29)==1 && key_state(1)==DARK);
    buttons(2);
    play_keys(0,1u<<24);
    assert(chorus.answer<0);
    play_keys(0,1u<<24);
    knob(2,10);
    assert(chorus.count==VOICES);
    int outsider=0;
    while (seat_of(outsider)>=0) outsider++;
    buttons(1);
    for (int i=0;i<27;i++) if (keys[i]==outsider) play_keys(0,1u<<i);
    assert(seat_of(outsider)<0 && panel.knob[FLOCK_SIZE]==VOICES);
    knob(2,2-VOICES);
    select_scene(3);
    assert(seat_of(0)==0 && seat_of(29)==1);
    buttons(1u<<EDIT);
    assert(panel.page==1 && key_state(0)==DARK);
    buttons(1u<<REC);
    assert(panel.automatic && key_state(0)==MEMBER && panel.mute);
    silence(100);
    buttons(1u<<PLAY_STOP);
    process();
    assert(key_state(0)==ACTIVE && key_state(1)==DARK);
    paint(0);
    assert(screen[234*240+8]==PAPER && screen[234*240+22]==SLATE);
    play_keys(1,1);
    assert(!held && seat_of(0)<0 && seat_of(29)==0);
    for (int i=0;i<100;i++) process();
    assert(key_state(0)==DARK);
    play_keys(0,0);
    buttons(1u<<PLAY_STOP);
    buttons(2);
    assert(key_state(14)==MEMBER);
    buttons(1u<<REC);
    buttons(1u<<REC);
    assert(panel.automatic && key_state(14)==MEMBER && chorus.count==1);
    play_keys(0,1u<<24);
    assert(!chorus.count && !chorus.custom);
    buttons(1u<<PLAY_STOP);
    for (int i=0;i<2000;i++) { process(); assert(!sounding); }
    buttons(1u<<PLAY_STOP);
    printf("REC, FX, two banks, manual selection, levels, replies and silent editing passed.\n");
}

static void plate_test(void)
{
    for (int v=0;v<7;v++) {
        Light dawn=light_at(v,0),noon=light_at(v,CYCLE_MS/4);
        Light night=light_at(v,3*CYCLE_MS/4),again=light_at(v,CYCLE_MS);
        assert(!noon.moon && night.moon && !noon.stars && night.stars);
        assert(noon.y<dawn.y && night.y<dawn.y);
        assert(noon.colour.sky!=night.colour.sky && noon.colour.water!=night.colour.water);
        assert(dawn.x==again.x && dawn.y==again.y && dawn.colour.sky==again.colour.sky);
    }
    // The crescent's cutout and the sky just outside it must stay untouched.
    Light moon=light_at(WONDER,3*CYCLE_MS/4);
    moon.stars=0;
    rect(0,0,240,240,INK);
    sky(WONDER,0,&moon);
    assert(screen[moon.y*240+moon.x-15]==moon.glow);
    assert(screen[moon.y*240+moon.x]==INK);
    for (int i=0;i<240*240;i++) {
        int x=i%240-moon.x,y=i/240-moon.y;
        if (x*x+y*y>19*19) assert(screen[i]==INK);
    }
    // With identical colours, each valley should still have different terrain.
    static uint16_t terrain[7][240*138];
    for (int v=0;v<7;v++) {
        rect(0,0,240,240,INK);
        landscape(v,0,&moon);
        memcpy(terrain[v],screen,sizeof terrain[v]);
        for (int u=0;u<v;u++) {
            int diff=0;
            for (int i=240*80;i<240*138;i++) diff+=terrain[u][i]!=terrain[v][i];
            assert(diff>240*10);
        }
        for (int i=240*138;i<240*240;i++) assert(screen[i]==INK);
    }
    printf("Seven day/night cycles passed.\n");
}

static void idle_test(void)
{
    // Check the moving silhouette without the landscape or perch. Include
    // call arcs and sample between ticks to catch the extremes of flight.
    static uint16_t rest[240*138];
    uint32_t before=seed;
    for (int b=0;b<BIRDS;b++) {
        const Gesture *g=gestures+b;
        assert(g->out && g->back && g->times && (g->out+g->back)*g->times<=g->period);
        for (int i=0;i<2*g->period;i++) {
            for (int open=0;open<=FULL_CALL;open+=2) {
                Motion m=pose_at(b,(Song){open,open},i*FRAME_MS/2);
                m.blink=0; // Blinking alone does not count as a gesture.
                rect(0,0,240,240,0);
                bird(b,open,&m);
                for (int p=0;p<240*18;p++) assert(!screen[p]);
                for (int p=240*136;p<240*240;p++) assert(!screen[p]);
                assert(screen[m.head.y*240+m.head.x]);
                if (!open) {
                    if (!i) memcpy(rest,screen,sizeof rest);
                    if (i==2*g->out) assert(memcmp(rest,screen,sizeof rest));
                }
            }
        }
        if (poses[b].ground==FLOATING) {
            Motion start=pose_at(b,(Song){0},0),stroke=pose_at(b,(Song){0},8*FRAME_MS);
            assert((stroke.x-start.x)*poses[b].head.size>0 && stroke.y!=start.y);
        }
    }
    // Compare bill tips with the painted bark, including the recoil.
    for (int b=0;b<BIRDS;b++) if (poses[b].ground==BARK) {
        rect(0,0,240,240,0);
        footing(b,poses+b);
        int taps=0,touching=0;
        for (int i=0;i<gestures[b].period;i++) {
            Motion m=pose_at(b,(Song){0},i*FRAME_MS);
            Brush h=brush(m.head);
            int tip=16+plumage[b].bill;
            int x=h.x+dx(h,tip,-3),y=h.y+dy(h,tip,-3);
            int contact=screen[y*240+x]!=0;
            if (contact && !touching) taps++;
            if (b==WOODPECKER) assert(contact==m.blink && !(contact && touching));
            touching=contact;
        }
        assert(taps==(b==WOODPECKER?3:2));
    }
    Motion up=pose_at(HUMMINGBIRD,(Song){0},FRAME_MS);
    Motion down=pose_at(HUMMINGBIRD,(Song){0},3*FRAME_MS);
    assert(up.wing.angle-down.wing.angle>50);
    assert(pose_at(COOT,(Song){4,4},2*FRAME_MS).head.y<pose_at(COOT,(Song){0},2*FRAME_MS).head.y);
    assert(seed==before);
    printf("All 30 idle animations clear the header and controls. Pecking, hovering and swimming passed.\n");
}

static void call_test(void)
{
    buttons(1u<<PLAY_STOP);
    for (int b=0;b<BIRDS;b++) {
        sound_key(b);
        assert(!singing(b).open);
        int frames=0,high=0,accents_seen=0,last=0;
        for (int i=0;calls[0].end;i++) {
            process();
            if (i*BLOCK*1000/RATE<frames*FRAME_MS) continue;
            Song s=singing(b);
            assert(!singing((b+1)%BIRDS).open);
            assert(s.open>=0 && s.open<=FULL_CALL && s.lift<=FULL_CALL);
            if (s.open) assert(s.lift);
            if (s.open>high) high=s.open;
            if (s.open && !last) accents_seen++;
            last=s.open;
            if (b==MALLARD && frames==8) assert(!s.open && !s.lift);
            frames++;
        }
        assert(high>=3);
        if (b==RAVEN) assert(accents_seen==4);
        // The delayed copies are still playing after the direct voice ends.
        for (int i=0;i<100;i++) {
            process();
            assert(!singing(b).open && !singing(b).lift);
        }
    }
    sound_key(LOON);
    for (int i=0;i<400 && !singing(LOON).open;i++) process();
    assert(singing(LOON).open);
    for (int i=1;i<VOICES;i++) sound_key(i);
    assert(!singing(MALLARD).open && singing(LOON).open);
    sound_key(EAGLE); // steal the oldest voice
    assert(!singing(LOON).open && !singing(EAGLE).open);
    buttons(1u<<PLAY_STOP);
    for (int i=0;i<VOICES;i++) assert(!calls[i].meter);
    process();
    silence(8);
    printf("All 30 calls move their own portraits. Pauses, overlapping calls, echoes and voice reuse passed.\n");
}

static void style_test(void)
{
    int selected=panel.selected,scene=panel.scene;
    for (int i=1;i<=STYLES;i++) {
        style_key();
        assert(panel.style==i%STYLES && panel.selected==selected && panel.scene==scene);
        assert(!held && !panel.automatic && panel.mute);
        silence(3);
    }
    buttons(1u<<PLAY_STOP);
    for (int style=SONG;style<=BELLS;style++) {
        style_key();
        int maximum=0;
        for (int i=0;i<4*RATE/BLOCK;i++) {
            process();
            if (i==200 && style>SONG) {
                assert(score.part[style-2].mix>0 && score.part[style-1].mix>0);
            }
            for (int j=0;j<2*BLOCK;j++)
                if (abs(melody[j])>maximum) maximum=abs(melody[j]);
        }
        assert(maximum>1000 && score.part[style-1].mix==4096);
        assert(key_active(-11) && music_style()==style);
    }
    style_key();
    assert(panel.style==ROAM);
    for (int i=1;i<=4*SECTION;i++) {
        process();
        assert(music_style()==i/SECTION%4);
        if (i==SECTION-1) assert(!score.blend && !score.history);
    }
    style_key();
    assert(panel.style==DRONE && !key_active(-11));
    for (int i=0;i<2000;i++) process();
    assert(!score.blend && !score.history);
    for (int i=0;i<2*BLOCK;i++) assert(!melody[i]);
    // Change styles and tempo mid-phrase with all six singers active.
    panel.knob[MUSIC]=panel.knob[LIGHT]=panel.knob[PULSE]=panel.knob[ECHO]=100;
    panel.knob[ROOT]=11;
    for (int i=0;i<12000;i++) {
        if (i%370==0) style_key();
        if (i%113==0) sound_key(i%BIRDS);
        if (i%1000==0) knob(6,1);
        panel.knob[RATE_KNOB]=i%300<150?0:100;
        process();
    }
    buttons(1u<<PLAY_STOP);
    assert(!score.history && !score.blend);
    process();
    silence(80);
    printf("Music key, three melodic parts, crossfades, full Roam cycle, live changes and stop passed.\n");
}

static void theme_test(void)
{
    assert(night_at(0)==128 && night_at(CYCLE_MS/2)==128);
    assert(night_at(CYCLE_MS/4)==0 && night_at(3*CYCLE_MS/4)==256);
    for (uint32_t t=0;t<CYCLE_MS;t+=FRAME_MS) {
        int night=night_at(t);
        assert(night==night_at(t+CYCLE_MS));
        assert(abs(night-night_at(t+FRAME_MS))<=1);
        if (night!=128) assert(light_at(QUEST,t).moon==(night>128));
    }
    for (int v=QUEST;v<=VANISHING;v++) {
        const Theme *p=themes+v;
        int length=p->beats*8;
        assert((int)strlen(p->song)==length);
        assert((int)strlen(p->harp)==length/2 && (int)strlen(p->bells)==length/2);
        for (int u=0;u<v;u++) {
            assert(strcmp(p->song,themes[u].song) && strcmp(p->harp,themes[u].harp));
            assert(strcmp(p->bells,themes[u].bells));
        }
        for (int i=0;i<length;i++) {
            assert(p->song[i]=='.' || (p->song[i]>='1' && p->song[i]<='7'));
            for (int style=HARP;style<=BELLS;style++) {
                int degree=degree_at(p,style,i);
                assert(degree>=0 && degree<=9);
            }
        }
        select_scene(v);
        panel.style=SONG;
        int day_duration=0;
        for (int night=0;night<=1;night++) {
            samples=(uint64_t)RATE*(night?90:30);
            buttons(1u<<PLAY_STOP);
            for (int i=0;i<length;i++) {
                process();
                assert(score.scene==v && score.position==i);
                if (!i) {
                    assert(score.night==night*256);
                    assert(score.part[SONG-1].mix==4096);
                    assert((score.part[HARP-1].mix>0)==!night);
                    assert((score.part[BELLS-1].mix>0)==night);
                    if (!night) day_duration=score.duration;
                    else assert(score.duration>day_duration);
                }
                Part *lead=score.part+SONG-1;
                Note *last=lead->notes+(lead->next+3)%4;
                assert((last->age==1)==(p->song[i]!='.'));
                while (score.tick) process();
            }
            assert(!score.position);
            buttons(1u<<PLAY_STOP);
        }
    }
    // Cross dusk while stopped. A switch from the longest to the shortest
    // meter must enter on a fresh downbeat without retuning the old note.
    samples=(uint64_t)RATE*60-BLOCK;
    process(); // STOP fades the previous block to zero.
    silence(3);
    select_scene(WONDER);
    panel.style=BELLS;
    buttons(1u<<PLAY_STOP);
    score.position=77;
    score.scene=WONDER;
    process();
    Note *ringing=&score.part[BELLS-1].notes[0];
    uint32_t original=ringing->step;
    assert(original);
    select_scene(VANISHING);
    while (score.tick) process();
    process();
    assert(score.scene==VANISHING && !score.position && score.night>128);
    assert(ringing->step==original && ringing->gain);
    buttons(1u<<PLAY_STOP);
    printf("Seven themes, complete day/night phrases, sky clock and live meter changes passed.\n");
}

static void crossing_audio_test(void)
{
    // Listen through a live crossing with the same panel ticks as the device.
    stop_transport();
    select_scene(QUEST);
    buttons(1u<<REC);
    panel.style=SONG;
    panel.knob[CALL_RATE]=0;
    samples=0;
    journey_tick(0);
    buttons((1u<<SEQ)|(1u<<PLAY_STOP));
    samples=(uint64_t)(CYCLE_MS-HALF_FADE_MS-1000)*RATE/1000;
    while (samples<(uint64_t)CYCLE_MS*RATE/1000) process();
    assert(panel.scene==QUEST && score.scene==QUEST && journey.mix==128);
    assert(history==RING && score.history==4096 && score.blend);
    assert(!strings[2].left && !strings[3].right && !strings[4].left);
    int tonic=strings[0].step, fifth=strings[1].step;
    assert(tonic && fifth && strings[0].left && strings[1].right);
    Perch *old=chorus.seats;
    sing(old->bird,0,old);
    Call *last=0;
    for (int i=0;i<VOICES;i++)
        if (calls[i].end && !calls[i].age) last=calls+i;
    assert(last);
    int end=last->end;
    process();
    assert(panel.scene==LOVE && journey.mix==128 && chorus.gap);
    assert(last->end==end && last->age==1);
    assert(history==RING && score.history==4096 && score.blend);
    assert(strings[0].step==tonic && strings[1].step==fifth);
    while (score.scene!=LOVE && journey.elapsed<1000) process();
    assert(score.scene==LOVE && score.position==0);
    while (journey.elapsed<HALF_FADE_MS+1000) {
        process();
        assert(score.blend && live==4096);
    }
    assert(!journey.mix && gains[1]>gains[2] && space==256*valleys[LOVE].room);
    buttons((1u<<SEQ)|(1u<<PLAY_STOP)|(1u<<REC));
}

static void journey_test(void)
{
    crossing_audio_test();
    // Arm from a non-default valley and cross the millisecond wrap.
    uint32_t t=UINT32_MAX-CYCLE_MS/2;
    select_scene(WONDER);
    buttons(1u<<SEQ);
    journey_tick(t);
    assert(journey.on && panel.mute && !journey.elapsed && !journey.mix);
    buttons((1u<<PLAY_STOP)|(1u<<REC));
    visited=CONFERENCE;
    panel.style=ROAM;
    score.roam=SECTION+7;
    for (int k=0;k<7;k++) {
        int v=(WONDER+k)%7,next=(v+1)%7;
        journey_tick(t+CYCLE_MS-HALF_FADE_MS);
        assert(panel.scene==v && !journey.mix);
        int blend=0;
        for (int ms=1-HALF_FADE_MS;ms<=HALF_FADE_MS;ms++) {
            journey_tick(t+CYCLE_MS+ms);
            assert(panel.scene==(ms<0?v:next));
            assert(journey.mix>=0 && journey.mix<=128);
            int weight=ms<0?journey.mix:256-journey.mix;
            assert(weight>=blend && weight-blend<=1);
            blend=weight;
            if (journey.mix) assert(journey.other==(ms<0?next:v));
            if (ms!=-1 && ms!=0) continue;
            // Swap the two scenes at exactly 50%. Even the pool beneath
            // a water bird and the moon must match pixel for pixel.
            assert(journey.mix==128);
            static uint16_t before[PIXELS];
            uint32_t midnight=3*CYCLE_MS/4;
            Light l=light_at(panel.scene,midnight);
            rect(0,0,240,240,INK);
            backdrop(MALLARD,midnight,&l);
            if (ms<0) memcpy(before,screen,sizeof before);
            else assert(!memcmp(before,screen,sizeof before));
            assert(valley_mix(valleys[panel.scene].room,valleys[journey.other].room)
                   ==128*(valleys[v].room+valleys[next].room));
        }
        assert(blend==256 && journey.elapsed==HALF_FADE_MS);
        assert(panel.automatic && chorus.count==panel.knob[FLOCK_SIZE]);
        for (int i=0;i<chorus.count;i++)
            assert(valleys[next].flock & (1u<<chorus.seats[i].bird));
        assert(music_style()==SONG && score.roam==SECTION+7);
        t+=CYCLE_MS;
    }
    assert(panel.scene==WONDER);
    // Hold the route while stopped, even during a transition.
    t+=CYCLE_MS-1500;
    journey_tick(t);
    int mix=journey.mix;
    buttons(1u<<PLAY_STOP);
    t+=3*CYCLE_MS+777;
    journey_tick(t);
    assert(mix && journey.mix==mix && panel.scene==WONDER);
    buttons(1u<<PLAY_STOP);
    toggle_bird(chorus.seats[0].bird);
    chorus.seats[0].due=456;
    int bird=chorus.seats[0].bird;
    t+=1500;
    journey_tick(t);
    assert(panel.scene==VANISHING && !journey.elapsed && journey.mix==128);
    assert(chorus.custom && seat_of(bird)==0 && chorus.seats[0].due==456);
    buttons(1u<<SEQ);
    journey_tick(t+600);
    assert(!journey.on && journey.mix && journey.mix<128);
    journey_tick(t+1500);
    assert(!journey.mix && panel.scene==VANISHING);
    buttons(1u<<SEQ);
    journey_tick(t+CYCLE_MS);
    knob(6,1);
    assert(!journey.on && !journey.mix && panel.scene==QUEST);
    buttons(1u<<SEQ);
    play_keys(0,1u<<3);
    journey_tick(t+4*CYCLE_MS);
    assert(!journey.on && panel.scene==LOVE);
    printf("Journey passed all seven crossings, clock wrap, pause, flock and manual control checks.\n");
}

static void test(void)
{
    plate_test();
    idle_test();
    transport_test();
    echo_test();
    int nwhite=0,nblack=0;
    for (int k=0;k<27;k++) {
        if (keys[k]>=0) assert(keys[k]==nwhite++);
        else assert(-keys[k]==++nblack);
    }
    assert(nwhite==16 && nblack==11);
    for (int i=0;i<BIRDS;i++) {
        const Clip *c=clips+i;
        Reader r={0,c->first,48,c->first,0};
        int max=0;
        for (int n=0;n<c->length;n++) {
            if (n==cues[i].pos) {
                assert(r.index==cues[i].index && r.value==cues[i].value);
            }
            advance(&r,c);
            if (abs(r.value)>max) max=abs(r.value);
        }
        assert(max>13000);
        panel.selected=i;
        for (int v=0;v<7;v++) {
            select_scene(v);
            paint(1500*i);
            paint(3*CYCLE_MS/4);
        }
    }
    buttons(2);
    play_keys(1,1);
    assert(held==(1u<<15) && last_bird==15);
    buttons(1);
    play_keys(1,0);
    assert(held==(1u<<15));
    int gap=intervals[15];
    for (int i=0;i<gap-1;i++) process();
    assert(previous[15]==0 && intervals[15]==1);
    process();
    assert(previous[15]!=0 && intervals[15]>1);
    play_keys(0,0);
    assert(!held);
    for (int b=0;b<30;b++) {
        midi_event(0x7f009000u+((48u+b)<<16));
        assert(held==1u<<b && last_bird==b);
        int last=previous[b];
        for (int i=0;i<8;i++) {
            sound_key(b);
            assert(last!=previous[b]);
            last=previous[b];
            process();
        }
        midi_event(0x8000u+((48u+b)<<16));
        assert(!held);
    }
    assert(visited==CONFERENCE);
    paint(1500);
    buttons(1u<<FX);
    knob(2,9);
    assert(panel.knob[ROOT]==11);
    select_scene(6);
    strings[4].degree=6;
    process();
    knob(2,-100);
    knob(3,100);
    knob(4,100);
    knob(5,100);
    assert(panel.knob[LIGHT]==100 && panel.knob[BLOOM]==100);
    buttons(1u<<FX);
    assert(panel.page==2);
    for (int i=2;i<6;i++) knob(i,100);
    assert(panel.knob[PULSE]==100 && panel.knob[RANGE]==100);
    buttons(1u<<FX);
    buttons(1u<<FX);
    buttons(1u<<FX);
    assert(!panel.page);
    for (int i=2;i<6;i++) knob(i,100);
    buttons(1u<<REC);
    assert(panel.automatic && !panel.mute);
    for (int i=0;i<7;i++) {
        knob(6,1);
        knob(1,1);
        toggle_human(1+i%3);
        for (int t=0;t<11300;t++) {
            if (t<3000 && t%107==0) sound_key((t+i)%30);
            process();
        }
        if (i%3!=2) assert(!panel.intrusion);
    }
    buttons(1u<<REC);
    assert(!panel.mute && !panel.automatic);
    buttons(1u<<PLAY_STOP);
    assert(panel.mute);
    process();
    silence(1200);
    for (int i=0;i<2*BLOCK;i++) assert(block[i]==0);
    chorus_test();
    selection_test();
    assert(peak>1000000);
    printf("30 calls, 7 valleys, all controls, MIDI, stress, silent boot, transport, weave and echo bounds passed. Peak %d.\n",peak);
}

// Stream the LCD pixels to FFmpeg. The flock sheet crops below the names.
enum { MOVIE_CYCLE, MOVIE_IDLE, MOVIE_FLOCK };
static void movie(int mode)
{
    static const int selection[][3]={{LOON,CRANE,NUTHATCH},{WOODPECKER,HUMMINGBIRD,MALLARD}};
    static const int scenes[][3]={{LOVE,DETACHMENT,WONDER},{KNOWLEDGE,LOVE,QUEST}};
    static uint16_t frames[6][240*240];
    int cols=mode==MOVIE_FLOCK?6:3,rows=mode==MOVIE_FLOCK?5:1,height=mode==MOVIE_FLOCK?160:240;
    buttons(1u<<PLAY_STOP);
    for (int frame=0;frame<(mode==MOVIE_CYCLE?300:120);frame++) {
        uint32_t t=mode==MOVIE_CYCLE?frame*CYCLE_MS/300:(frame+24)*FRAME_MS;
        for (int row=0;row<rows;row++) {
            for (int i=0;i<cols;i++) {
                int b=mode==MOVIE_FLOCK?row*cols+i:selection[mode][i];
                panel.selected=b;
                bank_no=b/15;
                panel.scene=mode==MOVIE_FLOCK?b%7:scenes[mode][i];
                paint(t);
                memcpy(frames[i],screen,sizeof screen);
            }
            for (int y=0;y<height;y++)
                for (int i=0;i<cols;i++)
                    for (int x=0;x<240;x++) pixel(stdout,frames[i][y*240+x]);
        }
    }
}

int main(int argc,char **argv)
{
    panel.master=4095;
    start_sound();
    stop_transport();
    if (argc>1 && !strcmp(argv[1],"music-test")) { call_test();style_test(); }
    else if (argc>1 && !strcmp(argv[1],"theme-test")) theme_test();
    else if (argc>1 && !strcmp(argv[1],"journey-test")) journey_test();
    else if (argc>1 && !strcmp(argv[1],"cycle")) movie(MOVIE_CYCLE);
    else if (argc>1 && !strcmp(argv[1],"idle")) movie(MOVIE_IDLE);
    else if (argc>1 && !strcmp(argv[1],"flock")) movie(MOVIE_FLOCK);
    else if (argc>1 && !strcmp(argv[1],"styles")) styles_preview();
    else if (argc>1 && !strcmp(argv[1],"performance")) performance();
    else if (argc>1 && !strcmp(argv[1],"themes")) theme_movie(1);
    else if (argc>1 && !strcmp(argv[1],"day-night")) theme_movie(0);
    else if (argc>1 && !strcmp(argv[1],"journey")) journey_movie(0);
    else if (argc>1 && !strcmp(argv[1],"crossings")) journey_movie(1);
    else if (argc>1) preview();
    else test();
    return 0;
}
