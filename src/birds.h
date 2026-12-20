// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

// Each study has its own outline, head and wing axes, tail tip and footing.
// Body curves run from the rump over the back and return along the belly.
// Angles in degrees tilt the bill down when positive. Negative sizes face left.
typedef struct { uint8_t x,y; int8_t angle,size; } Axis;
enum { FLOATING, WADE, BANK, BRANCH, POST, REED, BARK, AIR };
typedef struct {
    uint8_t body[18];
    Axis head,wing;
    uint8_t tx,ty,hip,leg_y,ground;
} Pose;
static const Pose poses[BIRDS]={
    [LOON]={{65,99, 92,88,122,87, 143,86,150,78, 181,113,135,114, 81,117,65,99},
        {151,76,-14,30},{112,94,3,33},49,99,0,0,FLOATING},
    [CRANE]={{86,73, 104,53,132,59, 151,60,151,69, 135,88,104,81, 90,80,86,73},
        {152,38,-6,27},{112,67,26,33},65,83,116,74,WADE},
    [MALLARD]={{167,84, 146,91,129,83, 98,71,87,86, 67,107,112,112, 166,116,167,84},
        {98,63,6,-32},{131,92,2,-27},179,75,0,0,FLOATING},
    [KINGFISHER]={{84,97, 99,78,114,59, 145,48,148,73, 142,106,115,102, 98,101,84,97},
        {136,58,19,34},{113,80,-12,27},65,112,119,94,BRANCH},
    [GOOSE]={{176,97, 153,82,119,84, 91,80,81,95, 75,115,119,113, 165,113,176,97},
        {92,48,-18,-28},{134,92,4,-34},191,90,0,0,FLOATING},
    [COOT]={{88,83, 114,57,142,85, 162,99,136,110, 104,117,87,101, 82,96,88,83},
        {150,92,27,26},{113,88,18,23},78,61,0,0,FLOATING},
    [KILLDEER]={{88,75, 111,69,125,59, 145,47,153,62, 152,88,123,89, 107,88,88,75},
        {147,55,3,25},{119,74,12,26},54,63,119,80,BANK},
    [SNIPE]={{158,78, 137,48,103,62, 85,69,94,83, 119,105,144,88, 154,84,158,78},
        {99,73,49,-27},{129,70,7,-27},174,67,124,85,WADE},
    [SANDPIPER]={{91,61, 123,63,144,74, 156,86,135,91, 115,95,102,79, 96,71,91,61},
        {150,78,24,26},{119,72,28,23},71,41,117,78,WADE},
    [EAGLE]={{81,80, 99,66,132,63, 161,59,152,78, 142,94,113,87, 95,84,81,80},
        {153,67,10,31},{120,78,-59,34},55,86,0,0,AIR},
    [BLACKBIRD]={{95,91, 111,79,117,62, 143,44,145,68, 144,97,119,97, 105,97,95,91},
        {132,53,-32,28},{118,70,17,32},64,116,119,89,REED},
    [YELLOWTHROAT]={{137,97, 150,68,129,60, 103,48,102,70, 100,96,116,99, 132,102,137,97},
        {112,57,-15,-29},{130,76,-37,-22},151,124,118,88,REED},
    [MEADOWLARK]={{99,91, 100,71,106,54, 126,37,143,63, 168,99,126,99, 109,98,99,91},
        {122,53,-32,29},{111,74,-36,27},71,121,124,90,POST},
    [SAVANNAH]={{154,76, 142,65,120,66, 96,68,89,86, 91,106,128,100, 148,95,154,76},
        {95,85,34,-25},{126,79,2,-25},180,62,122,91,BANK},
    [HUMMINGBIRD]={{96,93, 103,73,126,60, 147,54,142,69, 135,86,113,90, 102,91,96,93},
        {139,58,-9,26},{115,76,15,28},74,116,0,0,AIR},
    [RAVEN]={{84,91, 92,56,114,51, 147,40,154,79, 158,109,114,100, 96,97,84,91},
        {118,48,-12,-36},{112,76,-15,35},55,115,122,91,POST},
    [MAGPIE]={{112,73, 129,62,149,62, 171,59,165,76, 158,98,138,90, 126,84,112,73},
        {160,58,13,26},{138,72,9,26},40,55,139,82,BANK},
    [JAY]={{139,95, 143,73,122,56, 104,46,91,70, 77,101,119,101, 133,100,139,95},
        {104,59,-7,-32},{121,81,-19,-28},178,121,113,92,BRANCH},
    [TURKEY]={{84,81, 96,58,129,63, 163,66,153,90, 149,102,119,100, 89,97,84,81},
        {153,52,2,25},{117,81,-15,31},0,0,121,91,BANK},
    [GROUSE]={{151,87, 145,62,116,61, 92,54,81,78, 70,103,113,104, 144,102,151,87},
        {94,60,-16,-27},{118,80,-7,-27},0,0,109,94,BANK},
    [WOODPECKER]={{113,104, 96,75,119,52, 139,38,148,59, 159,93,128,100, 120,102,113,104},
        {124,46,-7,29},{119,73,-52,27},93,127,132,85,BARK},
    [FLICKER]={{141,65, 116,52,99,73, 83,91,103,96, 123,103,139,80, 146,73,141,65},
        {94,86,39,-29},{124,70,19,-27},178,43,122,86,BANK},
    [NUTHATCH]={{121,46, 141,61,136,79, 134,108,116,91, 99,76,111,57, 117,50,121,46},
        {116,89,41,-27},{125,67,61,-24},127,27,115,69,BARK},
    [CHICKADEE]={{99,79, 100,57,127,60, 157,64,152,86, 144,109,113,101, 98,98,99,79},
        {139,64,12,31},{115,77,10,21},66,73,123,95,BRANCH},
    [FLYCATCHER]={{131,94, 151,68,132,51, 115,39,103,62, 94,85,113,95, 122,99,131,94},
        {118,48,0,-28},{131,70,-50,-26},146,118,116,88,POST},
    [PEWEE]={{98,91, 99,73,128,63, 151,54,152,69, 151,81,122,85, 109,87,98,91},
        {143,61,-25,24},{120,71,37,25},71,108,0,0,AIR},
    [WREN]={{91,76, 113,73,128,60, 145,48,149,74, 153,103,119,98, 99,94,91,76},
        {137,58,-28,27},{115,78,10,20},72,31,123,91,BRANCH},
    [CHIPPING]={{143,90, 126,64,103,65, 82,63,86,84, 89,104,115,100, 130,97,143,90},
        {97,68,7,-26},{118,81,-9,-24},177,105,111,93,BRANCH},
    [SWAINSON]={{144,80, 123,77,110,57, 85,39,82,73, 80,100,107,100, 127,100,144,80},
        {96,53,-24,-28},{119,77,4,-25},174,75,108,89,BANK},
    [HERMIT]={{93,84, 110,66,122,58, 148,42,151,72, 155,103,125,102, 107,101,93,84},
        {138,55,-17,31},{114,76,-4,26},58,64,125,94,BRANCH}
};

// Orient the drawing before rasterising, including the feather and face details.
typedef struct { int x,y,cosine,sine,dir; } Brush;
static Brush brush(Axis a)
{
    uint32_t phase=a.angle*11930465u;
    int scale=a.size<0?-a.size:a.size;
    return (Brush){a.x,a.y,wave_at(phase+0x40000000u)*scale>>10,
                   wave_at(phase)*scale>>10,a.size<0?-1:1};
}
static int dx(Brush m,int u,int v) { return m.dir*((u*m.cosine-v*m.sine+512)>>10); }
static int dy(Brush m,int u,int v) { return (u*m.sine+v*m.cosine+512)>>10; }

#include "idle.h"

static void draw(Brush m,int c,const int8_t *p,int n,int fill)
{
    int8_t points[32];
    if (n>(int)sizeof points) return;
    for (int i=0;i<n;i+=2) {
        points[i]=dx(m,p[i],p[i+1]);
        points[i+1]=dy(m,p[i],p[i+1]);
    }
    path(m.x,m.y,c,points,n,fill);
}
#define PATCH(m,c,...) do { static const int8_t pts[]={__VA_ARGS__}; \
    draw(m,c,pts,sizeof pts,1); } while (0)
#define LINE(m,c,...) do { const int8_t pts[]={__VA_ARGS__}; \
    draw(m,c,pts,sizeof pts,0); } while (0)
static void dot(Brush m,int u,int v,int r,int c)
{
    oval(m.x+dx(m,u,v),m.y+dy(m,u,v),r,r,c);
}

static void footing(int b,const Pose *q)
{
    int h=q->hip,dir=q->head.size<0?-1:1;
    switch (q->ground) {
    case AIR: case FLOATING: return;
    case BRANCH: perch(); break;
    case POST:
        rect(h-18,111,36,19,INK);
        oval(h,111,18,3,SLATE);
        for (int i=-14;i<16;i+=7) stroke(h+i,115,h+i+1,126,SLATE);
        break;
    case BARK: {
        int tree=b==WOODPECKER?174:78;
        SHAPE(tree,74,INK,-8,64, -4,12,-13,-37, 1,-45,9,-38, 8,0,15,64);
        for (int i=-6;i<=6;i+=6) CURVE(tree+i,74,SLATE,0,-38,-2,10,5,55);
        sprig(tree,49,dir);
        for (int i=-1;i<=1;i+=2) {
            int v=q->leg_y+i*8,u=tree-dir*9;
            stroke(h,v,u,v-2,GOLD);
            stroke(u,v-5,u,v+3,GOLD);
            stroke(u,v-5,u+dir*3,v-6,GOLD);
        }
        return;
    }
    case REED:
        for (int i=-1;i<=1;i++) {
            int u=h+27*i*dir;
            CURVE(u,96,MINT,0,40,-2,9,10*dir,-28);
            oval(u+10*dir,63,3,10,RGB(0xb27741));
            SHAPE(u,126,RGB(0x409681),0,0, 0,-27,-20,-33, -6,-15,0,0);
        }
        break;
    case BANK:
        SHAPE(119,132,INK,-96,4,-35,-27,4,-20,61,-21,96,4);
        CURVE(119,132,SLATE,-96,4,-35,-27,4,-20,61,-21,96,4);
        for (int i=0;i<14;i++) rect(77+i*19%86,119+i*7%11,3,1,SLATE);
        break;
    case WADE:
        for (int i=0;i<4;i++) rect(h-24+i*17%21,113+i*3,33-i*5,1,MINT);
        break;
    }
    for (int d=-1;d<=1;d+=2) {
        int step=b==KILLDEER?21:b==MAGPIE?16:b==SANDPIPER?13:7;
        int x=h+d*step,y=112;
        if (b==CRANE && d==1) { x+=16;y-=17; }
        if (q->ground==REED) { x=h+dir*3;y=103+4*d; }
        int k=h+6*d-dir*4,j=(q->leg_y+y)/2;
        stroke(h+5*d,q->leg_y,k,j,GOLD);
        stroke(k,j,x,y,GOLD);
        stroke(x-2*dir,y,x+7*dir,y,GOLD);
        stroke(x+7*dir,y,x+8*dir,y+2,GOLD);
    }
}

static void tail(int b,const Pose *q,const Plumage *p,int edge,const Motion *motion)
{
    int x=q->body[0]+motion->x,y=q->body[1]+motion->y;
    if (p->traits&FAN) {
        int big=b==TURKEY;
        x+=big?21:-16;
        for (int i=0;i<13;i++) {
            uint32_t angle=(i-2)*(96000000u+motion->tail*1000000u);
            int u=x+((wave_at(angle+0x40000000u)*(big?-49:35))>>15);
            int v=y-((wave_at(angle)*(big?46:32))>>15);
            oval(u,v,9,9,edge);
            oval(u,v,8,8,big?RGB(0xd29660):PAPER);
            oval(u,v,7,6,p->wing);
            for (int j=-5;j<=5;j++) {
                stroke(u+j,v,x,y,p->wing);
                stroke(u,v+j,x,y,p->wing);
            }
            stroke(u,v,x,y,edge);
        }
        return;
    }
    // Rotate the whole plume from the rump so its width stays constant.
    Brush axis=brush((Axis){x,y,motion->tail,32});
    int u=q->tx-q->body[0],v=q->ty-q->body[1];
    int span=b==WREN || b==MAGPIE?3:5;
    int wide=u*u>v*v;
    for (int i=-1;i<=1;i++) {
        int a=u+(wide?0:span*i),d=v+(wide?span*i:0);
        int side=wide?0:4,up=wide?4:0;
        int8_t plume[]={-u/2,-v/2, a/2-side*2,d/2-up*2,a-side,d-up,
            a+u/10,d+v/10,a+side,d+up, a/2+side*2,d/2+up*2,-u/2,-v/2};
        int c=b==HERMIT?RGB(0xbb542b):b==EAGLE?PAPER:p->wing;
        draw(axis,i==0?tint(c,edge,9):c,plume,sizeof plume,1);
        stroke(x,y,x+dx(axis,a,d),y+dy(axis,a,d),tint(c,PAPER,10));
    }
}

// Splayed flight feathers. The far wing passes behind the neck.
static void spread(Brush m,int c,int edge)
{
    for (int i=0;i<7;i++) {
        int u=-57+i*3,v=-13+i*5;
        int8_t feather[]={4,3, -26,v-10,u,v-4, u+4,v+3,u+11,v+3, -18,v+2,4,7};
        draw(m,i%2?c:tint(c,edge,10),feather,sizeof feather,1);
        LINE(m,tint(c,PAPER,9),u+5,v,-28,v+1,-4,1);
    }
    PATCH(m,c,-36,-15, -3,-12,8,4, 0,18,-36,-15);
}

static void mantle(int b,Brush m,int edge,int light)
{
    const Plumage *p=plumage+b;
    int f=p->traits;
    if (b==CRANE || b==PEWEE || b==EAGLE || b==BLACKBIRD) {
        spread(m,p->wing,edge);
        if (b==BLACKBIRD) {
            PATCH(m,GOLD,-25,-9, -6,-12,7,1, 1,14,-25,-9);
            PATCH(m,p->mark,-22,-10, -3,-16,7,1, -1,9,-22,-10);
        }
    } else if (b==HUMMINGBIRD) {
        PATCH(m,p->wing,4,7,-28,3,-54,-32,-18,-29,4,7);
        for (int i=0;i<5;i++) LINE(m,light,-44+i*6,-26+i*2,-18,-4,-2+i,2);
    } else {
        PATCH(m,edge,-48,15, -24,0,-14,-8, 6,-21,16,-6,
              14,15,-48,15);
        PATCH(m,p->wing,-45,10, -25,0,-16,-9, 6,-24,16,-7,
              15,10,-45,10);
        for (int i=0;i<4;i++)
            LINE(m,light,-41+i*5,10+i, -20+i*3,4+i*2, -8+i*5,-6+i*3);
        PATCH(m,light,-24,1, -2,-24,15,-10, 9,1,-24,1);
        PATCH(m,p->wing,-22,-1, -2,-25,15,-10, 6,-1,-22,-1);
        if (f&SPOTS) {
            for (int i=0;i<5;i++) for (int j=0;j<2;j++)
                dot(m,i*5+j*2-15,-4-i+j*5,1,b==LOON||b==WOODPECKER?PAPER:light);
        } else {
            for (int i=0;i<3;i++)
                LINE(m,light,-15+i*6,-5-i, -10+i*6,-2-i,-7+i*6,-8-i);
        }
        if (b==MAGPIE || b==JAY)
            PATCH(m,p->mark,-9,-9, 3,-20,14,-10, 6,-1,-9,-9);
    }
}

static void profile(int b,Brush m,int open,int blink,int light)
{
    const Plumage *p=plumage+b;
    int f=p->traits,head=p->crown;
    if (b==KINGFISHER) {
        PATCH(m,head,-26,-7,-9,-22,3,-14, -2,6,-26,-7);
        for (int i=0;i<6;i++) {
            int u=-31+i*4,v=-4-i*4;
            const int8_t plume[]={-10,5,-12,-2,u,v, -5,v+4,9,-5};
            draw(m,head,plume,sizeof plume,1);
            LINE(m,light,u+4,v+2,-14,-7,-8,-6);
        }
    } else if (b==FLYCATCHER || b==PEWEE) {
        PATCH(m,head,4,0, -9,-2,-20,-13, -3,-15,4,-11);
    } else if (f&CREST) {
        PATCH(m,head,-9,5, -15,-6,-28,-20, -10,-19,6,-11);
        PATCH(m,head,-3,0, -12,-15,-19,-27, 2,-18,9,-10);
        LINE(m,light,-22,-16,-9,-10,-4,-8);
    }
    if (b==CRANE || b==TURKEY || b==HUMMINGBIRD || b==SANDPIPER) {
        PATCH(m,head,-13,1,-9,-11,1,-11, 13,-11,16,0,8,17,-13,1);
        if (b==CRANE) PATCH(m,RUST,-10,-4,-3,-18,14,-4,4,0,-10,-4);
    } else if (b==EAGLE) {
        PATCH(m,INK,-25,11,-16,-20,0,-18, 15,-18,20,-1,12,21,0,21);
        PATCH(m,head,-22,9,-16,-17,0,-16, 14,-16,18,1,11,18,2,21);
        for (int i=0;i<4;i++) {
            int u=i*6,v=i*3;
            int8_t ruff[]={u-19,v,u-16,v+10,u-18,v+16,u-8,v+11,u-6,v};
            draw(m,head,ruff,sizeof ruff,1);
        }
    } else PATCH(m,head,-20,5, -15,-16,0,-16, 15,-16,17,0,
          14,16,1,15, -8,15,-20,5);
    if ((f&CAP) && b!=CRANE && b!=CHICKADEE && b!=WOODPECKER) {
        PATCH(m,p->mark,-16,-4, -10,-17,1,-16, 12,-16,15,-6,
              0,-11,-16,-4);
        PATCH(m,p->mark,-17,4, 0,-6,15,-3, 10,1,-17,4);
    }
    if (b==KINGFISHER || b==GOOSE || b==MAGPIE ||
        b==WOODPECKER || b==NUTHATCH || b==CHICKADEE)
        PATCH(m,PAPER,-14,4, -3,8,10,3, 2,15,-14,4);
    if (b==GOOSE) PATCH(m,PAPER,-5,6,10,-3,13,4, 11,13,0,14);
    if (b==WOODPECKER) PATCH(m,GOLD,-11,-11,1,-22,12,-10,1,-14,-11,-11);
    if (b==WOODPECKER || b==CHICKADEE) LINE(m,PAPER,-15,-2,0,-10,11,-6);
    if (b==FLICKER) PATCH(m,RUST,-16,-5,-12,-11,-6,-12,-14,-4,-18,2);
    if (b==RAVEN || b==JAY) {
        for (int j=0;j<3;j++)
            LINE(m,light,-11+j*4,5,-8+j*4,11,-9+j*4,11);
    }
    int bill=b==EAGLE || b==MALLARD ? GOLD : b==COOT ? PAPER : INK;
    int tip=16+p->bill;
    if (b==EAGLE || b==MALLARD || b==COOT) {
        int hook=b==EAGLE?5:0;
        const int8_t billtop[]={11,-6, tip+1,-11-open,tip,hook-open, tip-6,-open,12,0};
        draw(m,INK,billtop,sizeof billtop,1);
        const int8_t colour[]={12,-5, tip,-9-open,tip-1,hook-open-1, tip-6,-open,12,-1};
        draw(m,bill,colour,sizeof colour,1);
        const int8_t chin[]={12,0,20,0,tip-3,open,18,9,12,3};
        draw(m,INK,chin,sizeof chin,1);
        LINE(m,bill,13,2,18,5,tip-5,1+open);
        dot(m,16,-4,1,INK);
    } else if (b==HUMMINGBIRD) {
        LINE(m,INK,13,-2,30,-6,tip,-10-open);
        LINE(m,INK,13,0,30,-4,tip,-10+open);
    } else {
        int depth=b==RAVEN?9:5;
        const int8_t upper[]={13,-4, 17,-depth,tip,-3-open, 19,-1,13,0};
        draw(m,bill,upper,sizeof upper,1);
        const int8_t lower[]={13,0, 18,1,tip-1,-2+open, 18,5,13,2};
        draw(m,bill,lower,sizeof lower,1);
        LINE(m,tint(bill,PAPER,10),16,-3,18,-3,tip-4,-3-open);
    }
    if (blink) {
        LINE(m,GOLD,1,-3,5,0,9,-3);
    } else {
        int r=m.cosine*m.cosine+m.sine*m.sine<850000?3:4;
        dot(m,5,-3,r,b==LOON?RUST:GOLD);
        dot(m,5,-3,r-1,INK);
        dot(m,6,-4,0,PAPER);
    }
    if (b==EAGLE) PATCH(m,INK,-5,-10,4,-8,13,-6,10,-3,-5,-10);
    for (int i=0;i<(open+1)/2;i++) {
        int q=tip+5+i*5,w=3+i*3,v=b==HUMMINGBIRD?-10:-2;
        LINE(m,INK,q-1,v-w,q+w-1,v,q-1,v+w);
        LINE(m,PAPER,q,v-w,q+w,v,q,v+w);
    }
}

static void bird(int b,int open,const Motion *motion)
{
    const Plumage *p=plumage+b;
    const Pose *q=poses+b;
    int edge=tint(p->wing,INK,21),light=tint(p->wing,PAPER,9);
    int shade=tint(p->coat,p->wing,11);
    int x=motion->x,y=motion->y;
    Brush m=brush(motion->head);
    tail(b,q,p,edge,motion);
    if (b==EAGLE || b==PEWEE || b==BLACKBIRD) {
        int sweep=motion->wing.angle-q->wing.angle;
        spread(brush((Axis){124+x,70+y,47+sweep/2,b==BLACKBIRD?-25:25}),edge,INK);
    } else if (b==HUMMINGBIRD) {
        Axis far=motion->wing;
        far.angle=10+far.angle/2;
        PATCH(brush(far),edge,4,7, -20,3,-23,-38, 2,-15,4,7);
    }
    int8_t outline[18];
    for (int i=0;i<18;i+=2) {
        outline[i]=q->body[i]-120;
        outline[i+1]=q->body[i+1]-80;
    }
    path(120+x,82+y,shade,outline,18,1);
    path(120+x,80+y,p->coat,outline,18,1);
    if (b==CRANE) {
        SHAPE(m.x,m.y,shade,-9,-4,-27,12,-17,36,-11,37,0,30,-11,17,3,1);
        SHAPE(m.x,m.y,p->coat,-6,-3,-21,15,-14,34,-9,34,0,30,-11,17,3,1);
    } else if (b==GOOSE) {
        SHAPE(m.x,m.y,p->crown,-10,2,-1,17,-6,41,8,55,24,41,6,25,10,-2);
        CURVE(m.x,m.y,light,6,0,3,22,19,41);
    } else if (b==LOON || b==MALLARD || b==TURKEY) {
        PATCH(m,p->crown,-13,-2,-5,12,-18,27,-4,37,11,29,6,15,12,0);
        if (b==LOON) for (int i=0;i<6;i++) LINE(m,PAPER,-10+i*2,13,-11+i*2,16,-12+i*2,19);
        if (b==MALLARD) {
            PATCH(m,p->mark,-14,17,-5,22,10,15,20,29,13,37,-2,38,-14,17);
            LINE(m,PAPER,-12,16,0,20,10,15);
        }
        if (b==TURKEY) PATCH(m,p->mark,-5,0,-9,20,10,28,15,28,10,13,8,0,-5,0);
    } else if (b==KILLDEER) {
        SHAPE(145,54,p->mark,-20,10,0,17,8,2,6,18,-1,18,-12,18,-20,10);
        SHAPE(140,61,p->mark,-20,8,0,18,11,2,9,18,-1,18,-12,18,-20,8);
    } else if (b==GROUSE) {
        for (int i=-2;i<=2;i++) oval(110+i*4,66+i,7,9,p->mark);
    } else if (b==MEADOWLARK || b==FLICKER) {
        int x=b==FLICKER?106:130;
        SHAPE(x,75,INK,-15,-10,-5,-2,14,-10,9,-2,1,4,-10,0,-15,-10);
    } else if (p->traits&BIB) {
        PATCH(m,p->mark,-14,3, -10,12,13,6, 14,16,7,22, -8,20,-14,3);
        if (b==KINGFISHER) PATCH(m,p->wing,-16,4,-5,14,13,5,14,13,8,16,-10,15,-16,4);
    }
    if (b==SANDPIPER) {
        for (int i=0;i<5;i++)
            oval(121+i*4,83+(i%2)*3,1,1,p->mark);
    } else if ((p->traits&SPOTS) && b!=LOON && b!=WOODPECKER) {
        int x=(q->body[8]+q->body[12])/2,y=q->body[13]-18;
        for (int i=0;i<3;i++) for (int j=0;j<3;j++) {
            int u=x+(i*6-j*3-5)*m.dir,v=y+j*5-i;
            if (screen[v*240+u]!=p->coat) continue;
            SHAPE(u,v,p->mark,0,-1, 4,0,0,3, -2,1,0,-1);
        }
    }
    mantle(b,brush(motion->wing),edge,light);
    profile(b,m,open,motion->blink,light);
}

// Break the reflection into drifting bands, using the original artwork
// above the waterline. Let the valley show through between the ripples.
enum { WATERLINE=108 };
static void reflection(uint16_t *background,uint32_t t)
{
    for (int j=0;j<17;j++) {
        uint32_t phase=t*2400000u+j*1030000000u;
        int shift=(wave_at(phase)*(j+2))>>16;
        int fade=15+j/2+(wave_at(phase+0x40000000u)>>12);
        const uint16_t *src=screen+(WATERLINE-1-3*j)*240;
        uint16_t *dst=background+(WATERLINE+j)*240+shift;
        for (int u=16;u<224;u++)
            if (src[u]) dst[u]=tint(src[u],dst[u],fade);
    }
}

// Reuse the portrait underlay while dissolving two landscapes.
enum { PIXELS=240*138 };
static uint16_t background[PIXELS];

static void habitat(int b,int scene,uint32_t t,const Light *l)
{
    landscape(scene,t,l);
    const Pose *q=poses+b;
    // A shallow pool anchors water birds even in the dry valleys.
    if ((q->ground==FLOATING || q->ground==WADE || q->ground==REED)
        && scene!=QUEST && scene!=UNITY) {
        int water=l->colour.water;
        for (int j=0;j<29;j++) {
            int w=78-(j-13)*(j-13)/4+j*13%8;
            rect(120-w,103+j,2*w,1,tint(water,INK,j+3));
            if (j%3==1) rect(124-w+j*29%65,103+j,9+j%13,1,water);
        }
    }
}

// Isolate the silhouette from its perch. Working bottom-up keeps the row
// above intact for the rim light, including gaps between flight feathers.
static void portrait(int b,Song song,uint32_t t,const Light *l)
{
    const Pose *q=poses+b;
    Motion motion=pose_at(b,song,t);
    footing(b,q);
    if (b==PEWEE) {
        int x=179+(wave_at(t*1980000u)>>13),y=37+(wave_at(t*3110000u)>>14);
        oval(x-2,y,2,1,PAPER);
        oval(x+2,y-2,1,2,PAPER);
        stroke(x-1,y+1,x+2,y+3,INK);
    }
    for (int i=0;i<PIXELS;i++) {
        background[i]=screen[i];
        screen[i]=0;
    }
    bird(b,song.open,&motion);
    int floating=q->ground==FLOATING;
    if (floating) reflection(background,t);
    int rim=l->moon?l->stars+6:6;
    int bottom=floating?WATERLINE*240:PIXELS;
    for (int i=PIXELS-1;i>=0;i--) {
        int c=screen[i];
        if (!c || i>=bottom) screen[i]=background[i];
        else if (i>=240 && !screen[i-240])
            screen[i]=tint(c,l->glow,rim/2);
        else if (l->moon)
            screen[i]=tint(c,RGB(0x6985bc),l->stars/6);
    }
    if (floating) {
        int dir=q->head.size<0?-1:1;
        int x=120+motion.x;
        // Ripples spread back from the breast and fade past the tail.
        for (int i=0;i<6;i++) {
            int age=(t/FRAME_MS+i*9)%54;
            int u=x+dir*(40-2*age),v=WATERLINE+age/4+i%2;
            int c=tint(MINT,screen[v*240+u],age*age/90);
            rect(u-4-age/7,v,9+age/3,1,c);
        }
    } else if (b==WOODPECKER && !song.lift) {
        // A chip catches the light after each tap.
        const Gesture *g=gestures+b;
        for (int i=0;i<g->times;i++) {
            int age=(int)(t/FRAME_MS%g->period)-g->out-i*(g->out+g->back);
            if (age>=0 && age<6)
                rect(163-age*(2+i),45+age*age,2,2,i==1?PAPER:GOLD);
        }
    }
}
