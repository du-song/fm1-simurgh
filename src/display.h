// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include "play.h"

#define RGB(c) ((((c)>>8)&0xf800)|(((c)>>5)&0x7e0)|(((c)>>3)&31))
enum { INK=RGB(0x101c2a), PAPER=RGB(0xfff1d0), GOLD=RGB(0xf8bf70),
       MINT=RGB(0x86cabc), SLATE=RGB(0x314859), RUST=RGB(0xd76143) };
static uint16_t screen[240*240];
enum { FRAME_MS=90 };

static void rect(int x, int y, int w, int h, int c)
{
    int end=limit(x+w,0,240);
    for (int j=limit(y,0,240);j<y+h && j<240;j++)
        for (int i=limit(x,0,240);i<end;i++) screen[j*240+i]=c;
}

static void stroke(int x,int y,int u,int v,int c)
{
    int dx=x<u?u-x:x-u, dy=y<v? v-y:y-v;
    int sx=x<u?1:-1, sy=y<v?1:-1, d=dx-dy;
    for (;;) {
        if ((unsigned)x<240 && (unsigned)y<240) screen[y*240+x]=c;
        if (x==u && y==v) break;
        int e=d*2;
        if (e>-dy) {d-=dy;x+=sx;}
        if (e<dx) {d+=dx;y+=sy;}
    }
}

static void oval(int x,int y,int w,int h,int c)
{
    int a=w;
    for (int i=0;i<=h;i++) {
        while (a*a*h*h+i*i*w*w>w*w*h*h) --a;
        rect(x-a,y-i,2*a+1,1,c);
        rect(x-a,y+i,2*a+1,1,c);
    }
}

static const uint8_t type[][5]={
    {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
    {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
    {65,65,127,65,65},{32,64,64,64,63},{127,8,20,34,65},{127,64,64,64,64},
    {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
    {62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
    {63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},
    {3,4,120,4,3},{97,81,73,69,67},
    {62,65,65,65,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},
    {24,20,18,127,16},{39,69,69,69,57},{62,73,73,73,50},{1,113,9,5,3},
    {54,73,73,73,54},{38,73,73,73,62},{8,8,8,8,8},{0,0,3,0,0},
    {32,16,8,4,2},{8,8,62,8,8},{20,127,20,127,20},{0,0,0,0,0}
};
static int length_of(const char *s) { int n=0; while (s[n]) n++; return n; }

static void label(int x,int y,const char *s,int z,int c)
{
    for (;*s;s++,x+=6*z) {
        int a=*s;
        int k=a>='A' && a<='Z'?a-'A':a>='0' && a<='9'?26+a-'0':
              a=='-'?36:a==39?37:a=='/'?38:a=='+'?39:a=='#'?40:41;
        for (int i=0;i<5;i++)
            for (int j=0;j<7;j++)
                if (type[k][i]&(1<<j)) rect(x+i*z,y+j*z,z,z,c);
    }
}
static void centre(int x,int y,const char *s,int z,int c)
{
    label(x-(length_of(s)*6-1)*z/2,y,s,z,c);
}
static void number(int x,int y,int v,int z,int c)
{
    char n[4]={(char)('0'+v/100),(char)('0'+v/10%10),(char)('0'+v%10),0};
    centre(x,y,n+(v<100),z,c);
}

#include "plate.h"
#include "lettering.h"

// Sixteen white keys, with the eleven black keys between them.
static void keyboard(int y)
{
    if (panel.mute) {
        rect(8,y,224,15,GOLD);
        centre(120,y+4,"PRESS PLAY TO UNMUTE",1,INK);
        return;
    }
    int n=0;
    for (int i=0;i<27;i++) {
        int k=keys[i];
        if (k>=0) {
            static const int shades[]={SLATE,MINT,MINT,PAPER};
            int colour=shades[key_state(k)];
            rect(8+14*n++,y,13,14,colour);
        }
    }
    n=0;
    for (int i=0;i<27;i++) {
        int k=keys[i];
        if (k>=0) {n++;continue;}
        int x=8+14*n;
        rect(x-5,y,9,9,INK);
        if (key_active(k)) rect(x-4,y,7,8,k>=-7 ? GOLD : k>=-10 ? RUST : MINT);
    }
}

static void guide(const Light *l)
{
    static const char *const lines[]={
        "OCT - / +    TWO BANKS OF 15",
        "WHITE KEYS   TAP OR HOLD A BIRD",
        "LAST WHITE   SING SELECTION",
        "BLACK 1-7    SEVEN VALLEYS",
        "BLACK 8-10   JET / RAIL / MARKET",
        "BLACK 11     STYLE / ROAM",
        "SEQ          JOURNEY ON/OFF",
        "REC          CHORUS ON/OFF",
        "SELECT       BROWSE BIRDS",
        "ALGORITHM    TONE COLOUR",
        "PRESETS      VALLEY",
        "FX           K1-K4 / FIVE PAGES",
        "EDIT         ENTER/LEAVE CHORUS",
        "IN CHORUS    WHITE KEYS ADD/DROP",
        "HOME         CLOSE GUIDE"
    };
    const Palette *p=&l->colour;
    for (int y=0;y<45;y++)
        rect(0,y,240,1,tint(p->zenith,p->sky,y*20/45));
    int y=26+(l->y-50)*32/72;
    if (l->moon) crescent(196,y,13,l->glow);
    else oval(196,y,13,13,l->glow);
    rect(0,45,240,27,INK);
    for (int i=0;i<8;i++) {
        int x=i*7;
        cypress(x,46,11+(7-i)*3+i%2*7,INK);
        cypress(239-x,46,6+(7-i)*4+i%3*4,INK);
    }
    for (int x=0;x<240;x++) {
        int h=(x<120?120-x:x-120)/12;
        rect(x,45-h,1,h,INK);
    }
    star(64,16,2,GOLD);
    star(176,16,2,GOLD);
    title(120,11,"SIMURGH",7,4,PAPER);
    centre(120,29,"FIELD GUIDE",1,PAPER);
    centre(120,47,panel.mute ? "SILENT" : "PLAYING   /   PRESS STOP TO MUTE",1,
           panel.mute?GOLD:MINT);
    for (unsigned i=0;i<sizeof lines/sizeof lines[0];i++) {
        int y=62+i*10;
        label(19,y,lines[i],1,MINT);
        label(97,y,lines[i]+13,1,PAPER);
    }
    keyboard(218);
}

// Thirty stars become two wings. Their reflections follow the ripples.
static void conference(int scene,uint32_t t)
{
    uint32_t stars=visited;
    for (int i=0;i<BIRDS;i++) {
        if (!(stars & (1u<<i))) continue;
        int j=i%15,side=i/15;
        if (stars!=CONFERENCE) {
            int x=side?173+j*19%47:40+j*29%60;
            int y=24+(j*11+side*3)%20;
            if (side && x>190 && y<33) y+=10;
            if (i==last_bird && flash) star(x,y,3,PAPER);
            else rect(x,y,2,2,PAPER);
            continue;
        }
        int x=42+side*128+(j%5)*10+(j/5)*4;
        int y=24+9*(j/5)+(side?4-j%5:j%5)*2;
        if (side && panel.intrusion) y+=10;
        int up=1+(int)((t/250+i)%3);
        int ripple=wave_at(t*2160000u+i*417000000u)>>14;
        for (int d=-1;d<=1;d+=2) {
            stroke(x,y,x+3*d,y-up,PAPER);
            if (scene==QUEST || scene==UNITY)
                stroke(x+ripple,133-(y-22)/2,x+3*d+ripple,134-(y-22)/2,MINT);
        }
    }
}

static void backdrop(int b,uint32_t t,Light *l)
{
    int mix=journey.mix;
    if (mix) {
        Light other=light_at(journey.other,t);
        // A single moon travels between the openings in the two skylines.
        l->x=other.x=(valley_mix(l->x,other.x)+128)>>8;
        habitat(b,journey.other,t,&other);
        conference(journey.other,t);
        for (int i=0;i<PIXELS;i++) background[i]=screen[i];
    }
    habitat(b,panel.scene,t,l);
    conference(panel.scene,t);
    if (mix) {
        // Stagger the RGB565 steps across neighbouring pixels.
        for (int i=0;i<PIXELS;i++)
            screen[i]=tint(screen[i],background[i],(mix+((i*5+(i>>4))&7))>>3);
    }
}

static void paint(uint32_t t)
{
    static const char *const labels[]={"MUSIC","FIELD","ECHO","HUMAN","ROOT","LIGHT","TIDE","BLOOM",
        "PULSE","RATE","DRIFT","RANGE","MIN MS","MAX MS","REPEAT","TONE",
        "BIRDS","RATE","FAR","REPLY"};
    static const char *const pages[]={"MIX","TONE","WEAVE","ECHO","CHORUS"};
    static const char *const roots[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    static const char *const human[]={"","JET","RAIL","MARKET"};
    rect(0,0,240,240,INK);
    Light l=light_at(panel.scene,t);
    if (panel.help) {guide(&l);return;}
    // Hold the selection still while editing, even when another bird answers.
    int b=flash && panel.page!=CHORUS_PAGE ? last_bird : panel.selected;
    backdrop(b,t,&l);
    portrait(b,singing(b),t,&l);
    label(10,9,b>=15?"B":"A",1,GOLD);
    number(27,9,b+1,1,PAPER);
    const char *valley=valleys[panel.scene].name;
    int offset=length_of(valley)*3+10;
    star(120-offset,12,2,GOLD);
    star(120+offset,12,2,GOLD);
    centre(120,9,valley,1,PAPER);
    if (journey.on) {
        for (int i=0;i<7;i++) {
            int x=96+8*i;
            if (i==panel.scene) star(x,21,1,GOLD);
            else rect(x,21,2,1,MINT);
        }
    }
    const char *status=journey.on?"JOURNEY":panel.mute?"STOPPED":panel.automatic?"CHORUS":"PLAYING";
    int sx=231-length_of(status)*6;
    label(sx,9,status,1,panel.mute?GOLD:MINT);
    if (panel.mute) rect(sx-11,9,7,7,GOLD);
    else SHAPE(sx-11,12,MINT,0,-4,3,-2,6,0,3,2,0,4);
    if (panel.page==CHORUS_PAGE) {
        int member=seat_of(b)>=0;
        int full=chorus.count==VOICES;
        label(10,22,member?"IN":full?"FULL":"OUT",1,member?MINT:full?GOLD:PAPER);
    }
    if (panel.intrusion) {
        const char *name=human[panel.intrusion];
        label(231-6*length_of(name),22,name,1,GOLD);
    }
    species(clips[b].name);
    label(10,166,colours[panel.colour],1,MINT);
    if (panel.style==ROAM) star(47,169,2,GOLD);
    else rect(46,169,3,1,SLATE);
    label(55,166,styles[music_style()],1,PAPER);
    centre(120,166,pages[panel.page],1,GOLD);
    const char *hint=panel.page!=CHORUS_PAGE?(panel.style==ROAM?"ROAM":"HOME/HINT"):
        panel.automatic?(panel.mute?"ARMED":"ON"):"OFF";
    int right=231-6*length_of(hint);
    rect(147,169,right-154,1,SLATE);
    label(right,166,hint,1,panel.page==CHORUS_PAGE?GOLD:MINT);
    keyboard(222);
    for (int i=0;i<4;i++) {
        int k=panel.page*4+i,v=panel.knob[k],x=33+i*58;
        centre(x,182,labels[k],1,MINT);
        if (k==ROOT) centre(x,194,roots[v],2,PAPER);
        else number(x,194,v,2,PAPER);
        int full=k==FLOCK_SIZE ? VOICES : k==ROOT ? 12 : k==REPEATS ? 4 : (k==MIN_MS || k==MAX_MS) ? 990 : 100;
        int w=(v+(k==ROOT))*40/full;
        rect(x-20,214,41,1,SLATE);
        rect(x-20,214,w,1,GOLD);
        for (int j=-2;j<=2;j++) {
            int h=j<0?2+j:2-j;
            rect(x-20+w+j,214-h,1,h*2+1,GOLD);
        }
    }
}
