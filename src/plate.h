// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

// A path starts with x,y followed by quadratic control/end pairs. Each
// filled shape is a single span per scanline, closed with a straight edge.
static void path(int x,int y,int c,const int8_t *p,int count,int fill)
{
    int8_t left[256],right[256];
    int low=128,high=-129;
    int a=p[0],b=p[1],u=a,v=b;
    for (int i=2;i<=count;i+=4) {
        int close=i==count;
        if (close && !fill) break;
        int h=close?p[0]:p[i+2], k=close?p[1]:p[i+3];
        for (int j=1;j<=(close?1:16);j++) {
            int r=16-j;
            int m=close?h:(r*r*a+2*j*r*p[i]+j*j*h+128)>>8;
            int n=close?k:(r*r*b+2*j*r*p[i+1]+j*j*k+128)>>8;
            if (!fill) stroke(x+u,y+v,x+m,y+n,c);
            else {
                int steps=1+(n>v?n-v:v-n);
                for (int t=0;t<steps;t++) {
                    int row=v+(n>v?t:-t);
                    int col=t==0?u:t==steps-1?m:u+(m-u)*t/(steps-1);
                    int q=row+128;
                    if (row<low || row>high) {
                        left[q]=right[q]=col;
                        if (row<low) low=row;
                        if (row>high) high=row;
                    } else {
                        if (col<left[q]) left[q]=col;
                        if (col>right[q]) right[q]=col;
                    }
                }
            }
            u=m; v=n;
        }
        a=h; b=k;
    }
    for (int j=low;j<=high;j++)
        rect(x+left[j+128],y+j,1+right[j+128]-left[j+128],1,c);
}
#define SHAPE(x,y,c,...) do { static const int8_t points[]={__VA_ARGS__}; \
    path(x,y,c,points,sizeof points,1); } while (0)
#define CURVE(x,y,c,...) do { const int8_t points[]={__VA_ARGS__}; \
    path(x,y,c,points,sizeof points,0); } while (0)

static int tint(int a,int b,int n)
{
    int rb=0xf81f, g=0x07e0;
    return ((((a&rb)*(32-n)+(b&rb)*n)>>5)&rb) |
           ((((a&g)*(32-n)+(b&g)*n)>>5)&g);
}

static void star(int x,int y,int r,int c)
{
    rect(x-r,y,2*r+1,1,c);
    rect(x,y-r-1,1,2*r+3,c);
    if (r>2) rect(x-1,y-1,3,3,c);
}

typedef struct { uint16_t zenith,sky,haze,far,near,water; } Palette;
static const Palette twilight[]={
    {RGB(0x142741),RGB(0x437991),RGB(0xffbc76),RGB(0xbc7258),RGB(0x435061),RGB(0x38778b)},
    {RGB(0x291c39),RGB(0xb74b56),RGB(0xffb55c),RGB(0xce5945),RGB(0x733646),RGB(0xb9514b)},
    {RGB(0x0e2c3e),RGB(0x22888a),RGB(0xffdd9b),RGB(0x66aaa0),RGB(0x286273),RGB(0x399292)},
    {RGB(0x202641),RGB(0xb66954),RGB(0xffdf98),RGB(0xc37241),RGB(0x854136),RGB(0x697da0)},
    {RGB(0x112f38),RGB(0x397968),RGB(0xffd574),RGB(0x97954f),RGB(0x32605a),RGB(0x498070)},
    {RGB(0x221c44),RGB(0x8a477d),RGB(0xff9980),RGB(0xa84a72),RGB(0x57396c),RGB(0x8e568a)},
    {RGB(0x091830),RGB(0x394977),RGB(0xe2acc2),RGB(0x716498),RGB(0x394570),RGB(0x52669c)}
};

typedef struct {
    Palette colour;
    int x,y,glow,moon,stars;
} Light;

static Light light_at(int scene,uint32_t t)
{
    static const Palette day={RGB(0x1e4664),RGB(0x75cfe4),RGB(0xfff6d2),
        RGB(0x91c2b3),RGB(0x498693),RGB(0x4db4cb)};
    static const Palette night={RGB(0x080d23),RGB(0x172550),RGB(0x586596),
        RGB(0x344369),RGB(0x232e49),RGB(0x294164)};
    uint32_t phase=sky_phase(t);
    int height=wave_at(phase);
    int moon=height<0;
    int rise=moon?-height:height;
    int n=(rise+512)/1024;
    const Palette *p=twilight+scene,*q=moon?&night:&day;
    // Keep the high moon in the opening between the trees or peaks.
    static const uint8_t moon_x[]={167,165,141,169,155,173,164};
    Light l={
        .colour={tint(p->zenith,q->zenith,n),tint(p->sky,q->sky,moon?n*3/4:n*5/8),
            tint(p->haze,q->haze,moon?n:n*3/4),tint(p->far,q->far,moon?n*7/8:n*5/8),
            tint(p->near,q->near,n*3/4),tint(p->water,q->water,n*3/4)},
        .x=(moon?moon_x[scene]:120)-(wave_at(phase+0x40000000u)*(moon?-36:55)>>15),
        .y=122-(rise*72>>15), .moon=moon,
        .glow=moon?RGB(0xd2f2ff):tint(RGB(0xffca72),PAPER,n),
        .stars=moon?6+n*3/4:limit(6-n,0,6)
    };
    return l;
}

static void cypress(int x,int y,int h,int c)
{
    for (int i=0;i<h;i++) {
        int w=i*(h-i)*(h+i)/(h*h*3);
        rect(x-w,y-h+i,w*2+1,1,c);
    }
    if (h<30) return;
    int light=tint(c,MINT,8);
    stroke(x,y-h+9,x,y,light);
    for (int i=16;i<h-6;i+=5) {
        int w=i*(h-i)*(h+i)/(h*h*3);
        stroke(x,y-h+i+5,x+w-1,y-h+i,light);
        stroke(x,y-h+i+2,x-w+1,y-h+i-2,light);
    }
}

// Paint only the lit crescent so the cutout keeps the original sky gradient.
static void crescent(int u,int v,int r,int glow)
{
    int dx=r*4/9,dy=r/3;
    for (int y=-r;y<=r;y++) for (int x=-r;x<=r;x++)
        if (x*x+y*y<=r*r && (x-dx)*(x-dx)+(y+dy)*(y+dy)>r*r)
            rect(u+x,v+y,1,1,glow);
}

static void sky(int scene,uint32_t t,const Light *l)
{
    const Palette *p=&l->colour;
    int clouds=scene==KNOWLEDGE || scene>=WONDER ? 0 : 5;
    for (int i=0;i<clouds;i++) {
        int x=(int)((i*67+t/490)%300)-60,y=48+(i*13)%31;
        int c=tint(p->haze,p->sky,15);
        SHAPE(x,y,c,0,0, 14,0,18,-2, 23,-6,29,-3, 31,0,60,0);
        rect(x+14,y+3,26,1,c);
    }
    if (l->stars) for (int i=0;i<76;i++) {
        int x=(i*137+scene*71)%240,y=32+(i*i*7+i*5)%43;
        int c=tint(screen[y*240+x],PAPER,l->stars*(16+i%17)/32);
        if (i%11==0) star(x,y,1,c);
        else rect(x,y,1,1,c);
    }
    if (l->moon) {
        crescent(l->x,l->y,19,l->glow);
        return;
    }
    int r=30,a=r+3;
    int ring=tint(p->sky,GOLD,22);
    for (int j=0;j<=r+3;j++) {
        int last=a;
        while (a*a+j*j>(r+3)*(r+3)) a--;
        for (int d=-1;d<=1;d+=2) {
            rect(l->x-last,l->y+j*d,last-a+1,1,ring);
            rect(l->x+a,l->y+j*d,last-a+1,1,ring);
        }
    }
    oval(l->x,l->y,r,r,l->glow);
}

static void horizon(const Palette *p)
{
    for (int y=0;y<106;y++) {
        int c=y<16?p->zenith:y<57?tint(p->zenith,p->sky,(y-16)*32/41):
            tint(p->sky,p->haze,limit(y-57,0,32));
        rect(0,y,240,1,c);
    }
}

static void lake(int scene,uint32_t t,const Light *l,int reflection)
{
    const Palette *p=&l->colour;
    // Uneven overlapping ridgelines taper into the inlet.
    for (int x=0;x<240;x++) {
        int d=x<126?126-x:x-126;
        for (int i=0;i<3;i++) {
            uint32_t ph=(x+scene*41+i*78)*39123001u;
            int h=85+i*6-d*(3-i)/13+(wave_at(ph)>>13)+(wave_at(ph*3)>>15);
            h=limit(h,48,94);
            int c=i==0?p->far:i==1?p->near:tint(INK,p->near,12);
            rect(x,h,1,95-h,c);
            if (i==0 && wave_at(ph+0x40000000u)>8000)
                rect(x,h,1,1+d/38,tint(c,p->haze,15));
        }
    }
    for (int i=0;i<22;i++) {
        int d=(i*37+scene*13)%90;
        cypress(i%2?239-d:d,95,(100-d)*(8+i%9)/95,tint(INK,p->near,12));
    }
    for (int y=95;y<156;y++) {
        int depth=limit(y-95,0,32);
        rect(0,y,240,1,tint(p->water,INK,depth));
    }
    for (int i=0;i<72;i++) {
        int y=i*13%37;
        int x=(i*73+(wave_at(t*410000u+i*14510311u)>>13))%240;
        rect(x,96+y,3+i%15,1,tint(p->water,INK,y/2));
    }
    if (!reflection) return;
    int glow=tint(p->water,l->glow,limit(121-l->y,0,32));
    for (int i=0;i<19;i++) {
        int off=wave_at(t*900000u+i*1345000000u)>>12;
        int w=3+(i*13)%18;
        rect(l->x+off-w/2,96+i*2,w,1,tint(glow,INK,i*3/2));
    }
}

// Indices follow the recording log, in key order.
enum {
    LOON, CRANE, MALLARD, KINGFISHER, GOOSE, COOT, KILLDEER, SNIPE, SANDPIPER,
    EAGLE, BLACKBIRD, YELLOWTHROAT, MEADOWLARK, SAVANNAH, HUMMINGBIRD,
    RAVEN, MAGPIE, JAY, TURKEY, GROUSE, WOODPECKER, FLICKER, NUTHATCH,
    CHICKADEE, FLYCATCHER, PEWEE, WREN, CHIPPING, SWAINSON, HERMIT
};
enum { CAP=1, CREST=2, FAN=4, SPOTS=8, BIB=16 };
typedef struct { uint16_t coat, crown, wing, mark; uint8_t bill, traits; } Plumage;
#define P(a,b,c,d,e,f) {RGB(0x##a),RGB(0x##b),RGB(0x##c),RGB(0x##d),e,f}
static const Plumage plumage[]={
    P(fff1d2,102630,152c36,fff6db,24,SPOTS|BIB),
    P(d2cabc,c8c3b6,737f88,dc4431,26,CAP),
    P(d5cbb8,105b51,786f63,874431,15,BIB),
    P(fff1d5,365b70,365b70,b45f31,27,CREST|BIB),
    P(cbbb9a,122530,605549,fff2cf,13,BIB),
    P(354348,172633,293543,fff6e3,12,0),
    P(f8edd4,ad805d,906951,172631,12,BIB|CAP),
    P(d8b886,80603d,704f32,f5e4aa,33,SPOTS|CAP),
    P(f9edd4,936c49,885e43,49342b,20,SPOTS),
    P(483934,fff2d2,29292a,ffb939,13,0),
    P(192638,142531,13222c,e5442c,15,0),
    P(fac942,949558,757537,192831,10,BIB|CAP),
    P(fad64e,bba665,755337,232b31,19,BIB|SPOTS),
    P(f8dfaf,ae845a,806447,5f4635,8,SPOTS|CAP),
    P(f6e6cb,447e60,275444,d64960,30,BIB),
    P(233947,142331,101e2e,536778,21,0),
    P(f9ead8,0e2334,204a55,f7efd8,16,BIB),
    P(32629d,152d45,173e70,5193c0,16,CREST),
    P(6e4837,698a9e,372e2f,e15e42,11,FAN|BIB),
    P(c3a381,af8766,704832,33282a,10,FAN|CREST|SPOTS|BIB),
    P(e9e3ce,122632,182733,ffcd48,17,SPOTS|CAP),
    P(d6aa68,887d6a,825434,342c2c,16,BIB|SPOTS),
    P(ea9c60,e7dbbf,415a71,172c36,16,CAP),
    P(fff2d6,223039,627586,fff5d8,8,BIB|CAP),
    P(ebe8d5,626353,404849,998c74,12,CREST),
    P(dbd5b2,656b62,535b56,d6bd98,12,CREST),
    P(deaf7d,a57447,87552e,e3b987,13,0),
    P(ead9c4,dbc7a7,895943,b04628,8,CAP),
    P(f4dbb4,967758,755945,694630,12,SPOTS),
    P(fff0cd,9d7554,914c32,673821,12,SPOTS)
};
#undef P

static void sprig(int x,int y,int d)
{
    for (int i=0;i<4;i++) {
        int u=x+i*6*d,v=y-i*(i+1);
        stroke(u,v,u+6*d,v-2*i-2,GOLD);
        SHAPE(u,v-2,RGB(0x479789),0,0, -8,-2,-6,-10, 0,-7,0,0);
        SHAPE(u+4,v-2,MINT,0,0, 4,-6,11,-5, 8,0,0,0);
    }
    oval(x+24*d,y-20,3,3,RUST);
    star(x+24*d,y-20,1,GOLD);
}

static void shore(int scene,int side)
{
    int x=side?239:0,sign=side?-1:1;
    for (int i=0;i<55;i++) rect(x+sign*i,100+i/3,1,39-i/3,INK);
    for (int i=0;i<4;i++) {
        int h=47-i*11+((scene+2*side+i)%4)*6;
        if ((scene+side)%3==1) h=h*2/3;
        cypress(x+sign*(5+11*i),108+i*3,h,INK);
    }
    if (side) SHAPE(239,138,INK,0,-32, -40,-29,-92,0);
    else SHAPE(0,138,INK,0,-32, 50,-26,100,0);
    sprig(side?226:14,127,sign);
    int d=-sign;
    x=120+99*d;
    CURVE(x,131,RGB(0x579484),0,0,14*d,-16,17*d,-43);
    for (int i=0;i<4;i++) {
        int u=x+(10+i*2)*d,v=114-i*6;
        oval(u,v,2,2,i%2?GOLD:RUST);
        stroke(u,v,u-d,v-1,PAPER);
    }
}

#include "valleys.h"

static void perch(void)
{
    SHAPE(110,114,INK,-89,21, -35,-4,25,-2, 39,-1,68,-11,
          42,4,25,4, -21,4,-36,24, -64,24,-89,24);
    CURVE(110,114,RGB(0x50827b),-89,21, -35,-4,25,-2, 39,-1,68,-11);
    sprig(153,112,1);
}

#include "birds.h"
