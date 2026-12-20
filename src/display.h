// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include "play.h"

#define RGB(c) ((((c)>>8)&0xf800)|(((c)>>5)&0x7e0)|(((c)>>3)&31))
enum { INK=RGB(0x091d27), PAPER=RGB(0xffefd0), GOLD=RGB(0xffbb68),
       MINT=RGB(0x85dbbf), SLATE=RGB(0x294550), RUST=RGB(0xd76143) };
static uint16_t screen[240*240];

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

static void wedge(int x,int y,int u,int v,int w,int c)
{
    for (int i=-w;i<=w;i++) stroke(x,y+i,u,v,c);
}

static const uint8_t type[][5]={
    {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
    {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
    {65,65,127,65,65},{32,64,64,64,63},{127,8,20,34,65},{127,64,64,64,64},
    {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
    {62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
    {63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},
    {3,4,120,4,3},{97,81,73,69,67},
    {62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},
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

// Plumage follows bank order. A few marks carry most of the identification.
enum { SWIM=1, TALL=2, CAP=4, CREST=8, FAN=16, SPOTS=32, BIB=64, HOVER=128 };
typedef struct { uint16_t coat, crown, wing, mark; uint8_t bill, tail, traits; } Plumage;
#define P(a,b,c,d,e,f,g) {RGB(0x##a),RGB(0x##b),RGB(0x##c),RGB(0x##d),e,f,g}
static const Plumage plumage[]={
    P(fff1d2,102630,152c36,fff6db,24,29,SWIM|SPOTS|BIB),
    P(d2cabc,c8c3b6,737f88,dc4431,26,30,TALL|CAP),
    P(d5cbb8,105b51,786f63,874431,15,31,SWIM|BIB),
    P(fff1d5,365b70,365b70,b45f31,27,29,CREST|BIB),
    P(cbbb9a,122530,605549,fff2cf,13,34,SWIM|TALL|BIB),
    P(354348,172633,293543,fff6e3,12,28,SWIM),
    P(f8edd4,ad805d,906951,172631,12,35,TALL|BIB|CAP),
    P(d8b886,80603d,704f32,f5e4aa,33,33,SPOTS|CAP),
    P(f9edd4,936c49,885e43,49342b,20,34,TALL|SPOTS),
    P(483934,fff2d2,29292a,ffb939,13,40,0),
    P(192638,142531,13222c,e5442c,15,42,0),
    P(fac942,949558,757537,192831,10,38,BIB|CAP),
    P(fad64e,bba665,755337,232b31,19,38,BIB|SPOTS),
    P(f8dfaf,ae845a,806447,5f4635,8,38,SPOTS|CAP),
    P(f6e6cb,447e60,275444,d64960,30,31,HOVER|BIB),
    P(233947,142331,101e2e,536778,21,49,0),
    P(f9ead8,0e2334,204a55,f7efd8,16,64,BIB),
    P(32629d,152d45,173e70,5193c0,16,48,CREST),
    P(6e4837,698a9e,372e2f,e15e42,11,45,FAN|BIB),
    P(c3a381,af8766,704832,33282a,10,45,FAN|CREST|SPOTS|BIB),
    P(e9e3ce,122632,182733,ffcd48,17,41,SPOTS|CAP),
    P(d6aa68,887d6a,825434,342c2c,16,45,BIB|SPOTS),
    P(ea9c60,e7dbbf,415a71,172c36,16,30,CAP),
    P(fff2d6,223039,627586,fff5d8,8,40,BIB|CAP),
    P(ebe8d5,626353,404849,998c74,12,38,CREST),
    P(dbd5b2,656b62,535b56,d6bd98,12,37,CREST),
    P(deaf7d,a57447,87552e,e3b987,13,38,0),
    P(ead9c4,dbc7a7,895943,b04628,8,44,CAP),
    P(f4dbb4,967758,755945,694630,12,40,SPOTS),
    P(fff0cd,9d7554,914c32,673821,12,43,SPOTS)
};
#undef P

static void portrait(int b,int open,int breath)
{
    Plumage p=plumage[b];
    int f=p.traits, x=111, y=(f&SWIM)?110:99;
    if (f&HOVER) y=89+breath*3;
    int hx=x+18,hy=y-(f&TALL?34:20)-breath;
    if (f&FAN) {
        for (int i=0;i<12;i++) {
            int u=x-38-i*2, v=y+10-i*4;
            stroke(x,y,u,v,INK);
            oval(u,v,8,6,INK);
            oval(u,v,6,5,p.wing);
            stroke(u,v,x,y,p.coat);
        }
    } else {
        int ty=b==26?y-15:y+(f&SWIM?0:17);
        wedge(x-12,y+1,x-p.tail-15,ty,6,INK);
        wedge(x-12,y,x-p.tail-14,ty-2,4,p.wing);
        stroke(x-15,y-1,x-p.tail-15,ty-3,p.mark);
    }
    if (!(f&(SWIM|HOVER))) {
        for (int i=0;i<=10;i+=10) {
            stroke(x+i,y+5,x+i-4,122,GOLD);
            stroke(x+i-6,122,x+i+2,122,GOLD);
        }
    }
    if (f&TALL) {
        rect(hx-7,hy,13,y-hy,p.crown);
        rect(hx+3,hy,3,y-hy,p.coat);
    }
    oval(x,y-2,24,16,INK);
    oval(x,y-2,23,15,p.coat);
    oval(x+9,y-12,15,12,p.coat);
    if (f&BIB) oval(x+14,y-12,10,7,p.mark);
    oval(hx,hy,13,12,INK);
    oval(hx,hy,12,11,p.crown);
    if (f&CREST) {
        wedge(hx-4,hy-6,hx-18,hy-21,7,p.crown);
        wedge(hx-5,hy-5,hx-22,hy-14,6,p.crown);
    }
    if (f&CAP) {
        oval(hx-1,hy-8,9,3,p.mark);
        stroke(hx-10,hy-1,hx+9,hy-3,p.mark);
    }
    int bill=b==9||b==2?GOLD:b==5?PAPER:INK;
    wedge(hx+10,hy-1,hx+10+p.bill,hy-2-open,3,bill);
    wedge(hx+10,hy+2,hx+9+p.bill,hy-1+open,1,bill);
    oval(hx+4,hy-2,3,3,b==0?RUST:PAPER);
    oval(hx+4,hy-2,2,2,INK);
    rect(hx+5,hy-3,1,1,PAPER);
    int a=x-9,d=y-6;
    if (f&HOVER) {
        d-=10+open*3;
        wedge(x-9,y-8,x-33,d-14,7,p.wing);
        wedge(x-9,y-10,x-22,d-18,5,p.crown);
    }
    wedge(a,d,a-27,d+12,10,p.wing);
    oval(a,d,17,10,p.wing);
    for (int i=0;i<4;i++) stroke(a+2,d+i-2,a-21,d+4+i*2,SLATE);
    if (f&SPOTS) {
        for (int i=0;i<4;i++) for (int j=0;j<2;j++)
            oval((b==0 || b==20 ? a-10 : x+2)+i*4+j*2,(b==0 || b==20 ? d : y+3)+j*4,1,1,p.mark);
    } else if (!(f&BIB)) oval(a+10,d-3,6,3,p.mark);
    if (f&SWIM) {
        rect(72,121,83,5,SLATE);
        rect(94,122,61,1,PAPER);
    }
    if (open) {
        for (int i=0;i<3;i++) {
            int q=hx+17+p.bill+i*6;
            stroke(q,hy-3-i*2,q+2,hy,PAPER);
            stroke(q+2,hy,q,hy+3+i*2,PAPER);
        }
    }
}

static void landscape(int scene, uint32_t t)
{
    static const int sky[][3]={
        {RGB(0x477381),RGB(0xe7ad75),RGB(0x986d5d)},
        {RGB(0x80465a),RGB(0xffb377),RGB(0x884352)},
        {RGB(0x326d83),RGB(0x81d0bb),RGB(0x307683)},
        {RGB(0x4a5474),RGB(0xcabbb0),RGB(0x686483)},
        {RGB(0x265c62),RGB(0xd9c885),RGB(0x638563)},
        {RGB(0x463766),RGB(0xe39590),RGB(0x634882)},
        {RGB(0x132942),RGB(0x69879a),RGB(0x37526b)}
    };
    int top=sky[scene][0],bottom=sky[scene][1];
    for (int y=23;y<143;y++) {
        int a=limit(y-23,0,68);
        int colour=((top&0xf800)*(68-a)+(bottom&0xf800)*a)/68&0xf800;
        colour|=((top&31)*(68-a)+(bottom&31)*a)/68;
        colour|=((top&0x7e0)*(68-a)+(bottom&0x7e0)*a)/68&0x7e0;
        rect(0,y,240,1,colour);
    }
    int sun=174-scene*19;
    oval(sun,58,21,21,PAPER);
    if (scene==6) oval(sun-6,54,15,15,top);
    for (int i=0;i<7;i++) {
        int u=(39*i+t/364)%280-30;
        rect(u,43+5*i,16+i*3,1,PAPER);
    }
    for (int x=0;x<240;x++) {
        int h=0;
        for (int i=0;i<3;i++) {
            int a=(x+scene*17+i*63)%(94+i*12);
            if (a>47+i*6) a=94+i*12-a;
            h=54+i*24+a*2/3+(wave_at(x*286011177u+i*583929u)>>13);
            if (i==2) h=110+a/4;
            rect(x,h,1,143-h,i==0?sky[scene][2]:i==1?SLATE:INK);
        }
    }
    int trees=scene==1||scene==4?23:8;
    for (int i=0;i<trees;i++) {
        int x=i%2?239-i*4:i*4;
        int h=30+i*17%25;
        for (int y=0;y<h;y++) {
            int w=(y+y%9)/5;
            rect(x-w,113-h+y,2*w+1,1,INK);
        }
        rect(x-1,108,3,16,INK);
    }
    for (int i=0;i<10;i++) {
        int q=(i*43+t/138)%244;
        rect(q,123+i*7%16,5+i,1,i%3==0?MINT:SLATE);
    }
    rect(68,123,94,2,INK);
}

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

static void guide(void)
{
    static const char *const lines[]={
        "OCT - / +    TWO BANKS OF 15",
        "WHITE KEYS   TAP OR HOLD A BIRD",
        "LAST WHITE   SING SELECTION",
        "BLACK 1-7    SEVEN VALLEYS",
        "BLACK 8-10   JET / RAIL / MARKET",
        "REC          CHORUS ON/OFF",
        "SELECT       BROWSE BIRDS",
        "ALGORITHM    DRONE TIMBRE",
        "PRESETS      VALLEY",
        "FX           K1-K4 / FIVE PAGES",
        "EDIT         ENTER/LEAVE CHORUS",
        "IN CHORUS    WHITE KEYS ADD/DROP",
        "HOME         CLOSE GUIDE"
    };
    centre(120,10,"FIELD GUIDE",2,PAPER);
    int status=panel.mute ? GOLD : MINT;
    rect(8,32,224,19,status);
    centre(120,38,panel.mute ? "SIMURGH   /   SILENT" :
                               "PLAYING   /   PRESS STOP TO MUTE",1,INK);
    for (unsigned i=0;i<sizeof lines/sizeof lines[0];i++) {
        label(19,58+i*12,lines[i],1,MINT);
        label(97,58+i*12,lines[i]+13,1,PAPER);
    }
    keyboard(218);
}

// Thirty stars become two wings. Their reflections follow the ripples.
static void conference(uint32_t t)
{
    uint32_t stars=visited;
    for (int i=0;i<BIRDS;i++) {
        if (!(stars & (1u<<i))) continue;
        if (stars!=CONFERENCE) {
            int u=42+(i*79)%140,v=26+(i*19)%29;
            rect(u,v,2,2,PAPER);
            if (i==last_bird && flash) {
                rect(u-2,v,6,1,PAPER);
                rect(u,v-2,1,6,PAPER);
            }
            continue;
        }
        int side=i/15, j=i%15;
        int x=47+side*83+(j%5)*14+(j/5)*4;
        int y=30+12*(j/5)+(side?j%5:4-j%5)*2;
        int up=1+(int)((t/250+i)%3);
        int ripple=(wave_at(t*2160000u+i*417000000u)>>14);
        for (int d=-1;d<=1;d+=2) {
            stroke(x,y,x+3*d,y-up,PAPER);
            stroke(x+ripple,140-(y-28)/2,x+3*d+ripple,141-(y-28)/2,MINT);
        }
    }
}

static void paint(uint32_t t)
{
    static const char *const labels[]={"DRONE","FIELD","ECHO","HUMAN","ROOT","LIGHT","TIDE","BLOOM",
        "PULSE","RATE","DRIFT","RANGE","MIN MS","MAX MS","REPEAT","TONE",
        "BIRDS","RATE","FAR","REPLY"};
    static const char *const pages[]={"MIX","DRONE","WEAVE","ECHO","CHORUS"};
    static const char *const roots[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    static const char *const human[]={"","JET","RAIL","MARKET"};
    rect(0,0,240,240,INK);
    if (panel.help) {guide();return;}
    label(9,8,"SIMURGH",1,GOLD);
    centre(120,8,valleys[panel.scene].name,1,PAPER);
    centre(207,8,panel.mute?"STOPPED":panel.automatic?"CHORUS":"PLAYING",1,panel.mute?GOLD:MINT);
    landscape(panel.scene,t);
    conference(t);
    // Hold the selection still while editing, even when another bird answers.
    int b=flash && panel.page!=CHORUS_PAGE ? last_bird : panel.selected;
    int open=!panel.mute && (sounding&(1u<<b)) ? 2+(int)(t/140%3) : 0;
    portrait(b,open,t/840%2);
    rect(7,30,32,15,INK);
    label(11,34,b>=15?"B":"A",1,MINT);
    number(28,34,b+1,1,PAPER);
    if (panel.page==CHORUS_PAGE) {
        int member=seat_of(b)>=0;
        int full=chorus.count==VOICES;
        rect(7,46,44,14,INK);
        centre(29,49,member ? "IN" : full ? "FULL" : "OUT",1,member ? MINT : full ? GOLD : PAPER);
    }
    if (panel.intrusion) {
        rect(185,30,48,15,INK);
        centre(209,34,human[panel.intrusion],1,GOLD);
    }
    const char *name=clips[b].name;
    if (length_of(name)>19) {
        // Tighten the tracking on longer names while keeping the full height.
        int n=length_of(name), step=n>28?7:8, x=(240-step*n)/2;
        for (int i=0;i<n;i++) {
            char letter[2]={name[i],0};
            label(x+step*i,147,letter,1,PAPER);
        }
        for (int y=13;y>0;y--)
            for (int u=0;u<240;u++)
                screen[(147+y)*240+u]=screen[(147+y/2)*240+u];
    } else centre(120,147,name,2,PAPER);
    rect(10,174,37,1,SLATE);
    rect(203,174,27,1,SLATE);
    centre(75,171,colours[panel.colour],1,MINT);
    centre(118,171,pages[panel.page],1,GOLD);
    if (panel.page==CHORUS_PAGE)
        centre(174,171,panel.automatic ? (panel.mute ? "ARMED" : "ON") : "OFF",1,panel.automatic ? MINT : PAPER);
    else label(147,171,"HOME/HINT",1,PAPER);
    keyboard(222);
    for (int i=0;i<4;i++) {
        int k=panel.page*4+i,v=panel.knob[k],x=30+i*60;
        int colour=panel.page?GOLD:MINT;
        centre(x,184,labels[k],1,colour);
        if (k==ROOT) centre(x,196,roots[v],2,PAPER);
        else number(x,196,v,2,PAPER);
        int full=k==FLOCK_SIZE ? VOICES : k==ROOT ? 12 : k==REPEATS ? 4 : (k==MIN_MS || k==MAX_MS) ? 990 : 100;
        rect(x-21,214,42,3,SLATE);
        rect(x-21,214,(v+(k==ROOT))*42/full,3,colour);
    }
}
