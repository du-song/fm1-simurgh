// SPDX-License-Identifier: AGPL-3.0-only
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "display.h"

static int32_t block[2*BLOCK];
static int peak;
static void process(void)
{
    render(block);
    for (int i=0;i<2*BLOCK;i++) {
        assert(block[i]>=-8388608 && block[i]<=8388607);
        if (abs(block[i])>peak) peak=abs(block[i]);
    }
}

static void save_frame(int id)
{
    char path[64];
    snprintf(path,sizeof path,"build/lcd%02d.rgb",id);
    FILE *f=fopen(path,"wb");
    assert(f);
    for (int i=0;i<240*240;i++) {
        uint16_t c=screen[i];
        fputc((c>>11)*255/31,f);
        fputc(((c>>5)&63)*255/63,f);
        fputc((c&31)*255/31,f);
    }
    fclose(f);
}

static void record(FILE *f, int ms)
{
    for (int i=0;i<ms*441/640;i++) {
        process();
        for (int j=0;j<2*BLOCK;j++) {
            int x=block[j]>>8;
            fputc(x&255,f);
            fputc((x>>8)&255,f);
        }
    }
}

static void preview(void)
{
    paint(0);
    save_frame(30);
    buttons(1u<<PLAY_STOP);
    for (int i=0;i<30;i++) {
        panel.selected=i;
        bank_no=i/15;
        panel.scene=i%7;
        paint(i*1530);
        save_frame(i);
    }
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
    paint(250);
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

static void test(void)
{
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

int main(int argc,char **argv)
{
    (void)argv;
    panel.master=4095;
    start_sound();
    stop_transport();
    if (argc>1) preview();
    else test();
    return 0;
}
