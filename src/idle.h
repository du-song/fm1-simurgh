// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

// One excursion from the resting pose, sometimes repeated in a short bout.
// Timing is in LCD frames. Reach follows the bill, drop is positive down.
// Angles are in degrees, except for the two fanned tails (feather spacing).
typedef struct {
    uint8_t period,out,back,times;
    int8_t reach,drop,nod,wing,tail;
} Gesture;
static const Gesture gestures[BIRDS]={
    [LOON]        ={54,11,16,1,   2,-2,-12,  2,  0}, // lift the bill
    [CRANE]       ={58,14,20,1,   4, 8, 32,-19, -6}, // bow, sweeping wing down
    [MALLARD]     ={42, 5, 8,2,   3, 3, 12, -3,-10}, // double dabble
    [KINGFISHER]  ={36, 3,10,1,   4, 5, 22,  0, 12}, // sight a fish
    [GOOSE]       ={61,14,10,1,   3, 2, 23,  1,  4}, // survey the water
    [COOT]        ={21, 2, 5,3,   5, 6, 16, -3, 13}, // paddle, head pumping
    [KILLDEER]    ={35, 3, 4,2,   0, 6, 12, -4,-12}, // bob
    [SNIPE]       ={41, 3, 6,3,   2, 8, 13,  2, -8}, // probe the shallows
    [SANDPIPER]   ={26, 4, 5,2,   1, 5, 10,  8, 17}, // teeter
    [EAGLE]       ={49,15,22,1,   0, 2, 14, 42,  6}, // bank, look down
    [BLACKBIRD]   ={45, 4, 7,2,   1, 3,  9,-26, -5}, // flash the epaulet
    [YELLOWTHROAT]={26, 2, 6,1,   2, 0, 22,  6,-13}, // quick sideways glance
    [MEADOWLARK]  ={55, 9,14,1,   2, 4, 28, -3,  6}, // relax the singing pose
    [SAVANNAH]    ={31, 2, 5,2,   3, 7, 25,  3, -8}, // pick up seeds
    [HUMMINGBIRD] ={37, 4,12,1,   1, 0, 10,  0, 13}, // dart, then settle
    [RAVEN]       ={53, 6,17,1,   4, 4, 34,  0,  3}, // cock its head
    [MAGPIE]      ={44,12, 7,1,   1,-2,-12,  4, 18}, // sweep the long tail
    [JAY]         ={39, 3, 9,1,  -2,-2,-15,  9,-13}, // toss the crest
    [TURKEY]      ={65,18,23,1,   2, 3,  7,  7,-35}, // fold and reopen fan
    [GROUSE]      ={38, 3, 4,3,   1,-2, -8,-16, 15}, // drum
    [WOODPECKER]  ={29, 1, 2,3,  10, 2,  9, -3,  0}, // three taps on the bark
    [FLICKER]     ={43, 2, 8,2,   1, 7, 18, -5,-13}, // dig for ants
    [NUTHATCH]    ={34, 2, 4,2,   2,-2,-23,  4,  6}, // jab into the trunk
    [CHICKADEE]   ={29, 2, 8,1,  -1,-3,-32,  2, -6}, // look up
    [FLYCATCHER]  ={32, 1, 3,2,   0,-1, -6, 23, -4}, // wing flick
    [PEWEE]       ={46, 6,16,1,   2, 0, -5,  0, 10}, // sally toward the fly
    [WREN]        ={28, 6, 2,2,   2, 1,  9,  0,-31}, // snap the tail upright
    [CHIPPING]    ={24, 2, 3,2,   2, 1, 15, -4,  8}, // two short nods
    [SWAINSON]    ={47,10, 5,1,  -2, 1, 17,-13,  2}, // stretch a folded wing
    [HERMIT]      ={40, 3,23,1,   1, 2,  6,  1, 24}  // lift tail, lower slowly
};

typedef struct {
    Axis head,wing;
    int x,y,tail,blink;
} Motion;

typedef struct { int open,lift; } Song;
enum { FULL_CALL=6 };

// Read only the direct voices of the bird in this portrait. When two
// phrases overlap, use the stronger movement instead of adding them.
static Song singing(int b)
{
    int fast=0,slow=0;
    if (!panel.mute) for (int i=0;i<VOICES;i++) {
        uint32_t reading=calls[i].meter;
        if ((int)(reading>>16)!=b) continue;
        int peak=(reading>>8)&255,body=reading&255;
        if (peak>fast) fast=peak;
        if (body>slow) slow=body;
    }
    int step=call_ranges[b].step,gate=call_ranges[b].gate;
    int open=limit((fast-gate+step-1)/step,0,FULL_CALL);
    int lift=limit((slow-gate+step-1)/step,(2*open+2)/3,FULL_CALL);
    return (Song){open,lift};
}

// Head travel in pixels and rotation in degrees at the loudest accent.
// A feeding bird stretches up, an already upturned singer leans forward.
static const struct { int8_t reach,rise,tilt; } accents[BIRDS]={
    [LOON]={5,5,-11},        [CRANE]={4,3,11},       [MALLARD]={4,4,-13},
    [KINGFISHER]={3,5,-21},  [GOOSE]={5,3,9},        [COOT]={3,7,-10},
    [KILLDEER]={4,4,-17},    [SNIPE]={4,8,-13},      [SANDPIPER]={2,6,-16},
    [EAGLE]={4,3,-14},       [BLACKBIRD]={5,3,12},   [YELLOWTHROAT]={2,5,-9},
    [MEADOWLARK]={4,4,14},   [SAVANNAH]={2,7,-15},   [HUMMINGBIRD]={4,2,8},
    [RAVEN]={5,4,13},        [MAGPIE]={4,5,-17},     [JAY]={3,4,-13},
    [TURKEY]={3,5,-14},      [GROUSE]={3,4,-8},      [WOODPECKER]={10,-2,9},
    [FLICKER]={3,7,-17},     [NUTHATCH]={1,4,14},    [CHICKADEE]={2,4,-22},
    [FLYCATCHER]={4,3,-9},   [PEWEE]={3,2,10},       [WREN]={4,4,6},
    [CHIPPING]={3,4,-20},    [SWAINSON]={4,3,13},    [HERMIT]={3,5,-7}
};

// A late frame catches up without stepping the sequencer or drawing from
// the audio random stream. Swimming and flight continue through a song.
static Motion pose_at(int b,Song song,uint32_t t)
{
    const Pose *q=poses+b;
    const Gesture *g=gestures+b;
    uint32_t frame=t/FRAME_MS;
    int n=frame%g->period,beat=g->out+g->back;
    int a=0;
    if (n<beat*g->times) {
        n%=beat;
        a=n<g->out?32*n/g->out:32*(beat-n)/g->back;
        // Ease into long stretches, keeping the one-frame strikes crisp.
        if (g->out>3) a=(33792-wave_at(0x40000000u+a*0x04000000u))>>11;
    }
    int dir=q->head.size<0?-1:1;
    Motion m={.head=q->head,.wing=q->wing,.tail=g->tail*a/32};
    if (song.lift) {
        if (m.head.angle>20) m.head.angle=4;
        m.head.x+=dir*accents[b].reach*song.lift/FULL_CALL;
        m.head.y-=accents[b].rise*song.lift/FULL_CALL;
        m.head.angle+=accents[b].tilt*song.lift/FULL_CALL;
    } else {
        m.head.x+=dir*g->reach*a/32;
        m.head.y+=g->drop*a/32;
        m.head.angle+=g->nod*a/32;
        m.blink=b==WOODPECKER?a==32:(frame+7*b)%(47+b%11)==34;
    }
    // These two recordings include percussion from the bird itself.
    if (b==GROUSE && song.lift) a=song.open*32/FULL_CALL;
    if (b==WOODPECKER && song.lift) m.blink=song.lift==FULL_CALL;
    m.wing.angle+=g->wing*a/32;
    if (q->ground==FLOATING) {
        // Swim into a current. Short paddling strokes ride on a slower drift.
        uint32_t phase=t*(490000u+37000u*b);
        m.x=dir*((wave_at(phase)*3>>13)+(wave_at(phase*2)>>13)+(wave_at(phase*5)>>13));
        m.y=(wave_at(phase*5+0x40000000u)*3)>>16;
    } else if (b==HUMMINGBIRD) {
        m.x=a/3+(wave_at(t*1260000u)>>13);
        m.y=a/6+(wave_at(t*2390000u)>>13);
        // Four LCD frames per wingbeat, independent of the slower hover.
        m.wing.angle=-9+(wave_at(t*(0x40000000u/FRAME_MS))>>10);
    } else if (b==EAGLE) {
        m.x=wave_at(t*650000u)>>12;
        m.y=wave_at(t*1070000u)>>13;
    } else if (b==PEWEE) {
        m.x=a/2;
        m.y=(wave_at(t*1690000u)>>14)-a/6;
        m.wing.angle+=(wave_at(t*7200000u)>>10)-16;
    }
    m.head.x+=m.x;
    m.head.y+=m.y;
    m.wing.x+=m.x;
    m.wing.y+=m.y;
    return m;
}
