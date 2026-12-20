// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

// All clocks count audio blocks. Each valley has at least six distinct species.
// Only the first 'count' perches participate. Resizing preserves the others.
static struct {
    Perch seats[VOICES];
    int count, custom, answer, delay, gap, phrases;
} chorus;

static int rest_length(int rate)
{
    int quiet=100-rate;
    return 960+quiet*quiet*2;
}

static void chorus_retime(int old, int rate)
{
    // Preserve the fraction of the current wait when the rate changes.
    for (int i=0;i<chorus.count;i++) {
        Perch *p=chorus.seats+i;
        if (p->due>0) p->due=p->due*rest_length(rate)/rest_length(old);
    }
}

static void settle(Perch *p, int i)
{
    p->rest=0;
    p->due=i ? rest_length(panel.knob[CALL_RATE])*(12*i+random_below(35))/100 : 1;
}

// Stop the conversation without losing the chosen birds or their positions.
static void chorus_reset(void)
{
    chorus.delay=chorus.gap=chorus.phrases=0;
    chorus.answer=-1;
    for (int i=0;i<chorus.count;i++) settle(chorus.seats+i,i);
}

static int seat_of(int bird)
{
    for (int i=0;i<chorus.count;i++)
        if (chorus.seats[i].bird==bird) return i;
    return -1;
}

static void add_bird(int bird)
{
    static const int pans[VOICES]={-51,53,12,-22,80,-79};
    int used=0, slot=0;
    for (int i=0;i<chorus.count;i++) used |= 1<<chorus.seats[i].slot;
    while (used & (1<<slot)) slot++;
    Perch *p=chorus.seats+chorus.count;
    p->bird=bird;
    p->slot=slot;
    p->pan=pans[slot]+random_below(15)-7;
    p->depth=random_below(29)-14;
    p->tempo=80+random_below(41);
    settle(p,chorus.count++);
}

static void remove_bird(int index)
{
    // Fade just the departing singer. Let its reflections die away naturally.
    for (int i=0;i<VOICES;i++) {
        Call *v=calls+i;
        if (v->end && v->air && v->bird==chorus.seats[index].bird)
            v->end=limit(v->read.pos+v->ramp*4,0,v->end);
    }
    if (chorus.answer==index) chorus.answer=-1;
    else if (chorus.answer>index) chorus.answer--;
    chorus.count--;
    for (int i=index;i<chorus.count;i++) chorus.seats[i]=chorus.seats[i+1];
    if (!chorus.count) chorus_reset();
}

static void toggle_bird(int bird)
{
    int i=seat_of(bird);
    if (i>=0) remove_bird(i);
    else if (chorus.count<VOICES) add_bird(bird);
    else return;
    panel.knob[FLOCK_SIZE]=chorus.count;
    chorus.custom=chorus.count!=0;
}

static void chorus_resize(void)
{
    int count=panel.knob[FLOCK_SIZE];
    while (chorus.count>count) remove_bird(chorus.count-1);
    if (!count) chorus.custom=0;
    uint32_t pool=valleys[panel.scene].flock;
    for (int i=0;i<chorus.count;i++) pool &= ~(1u<<chorus.seats[i].bird);
    while (chorus.count<count) {
        int n=0, bird=0;
        for (int b=0;b<BIRDS;b++)
            if ((pool & (1u<<b)) && !random_below(++n)) bird=b;
        pool &= ~(1u<<bird);
        add_bird(bird);
    }
}

static int available(const Perch *p)
{
    if (p->rest || (held & (1u<<p->bird))) return 0;
    int free=0;
    for (int i=0;i<VOICES;i++) {
        if (!calls[i].end) free++;
        else if (calls[i].bird==p->bird) return 0;
    }
    return free>0;
}

// Pair phrases across the stereo field. A reply cannot start a chain.
static void invite(int lead, int duration)
{
    if (chorus.count<2 || random_below(100)>=panel.knob[RESPONSE]) return;
    int delay=duration+105+random_below(480);
    int best=-1;
    for (int i=0;i<chorus.count;i++) {
        Perch *p=chorus.seats+i;
        if (i==lead || p->rest>delay || (held & (1u<<p->bird))) continue;
        int score=random_below(60)+(p->pan*chorus.seats[lead].pan<0 ? 45 : 0);
        if (score>best) {
            best=score;
            chorus.answer=i;
            chorus.delay=delay;
        }
    }
}

static void chorus_tick(void)
{
    int candidate=-1, overdue=0;
    for (int i=0;i<chorus.count;i++) {
        Perch *p=chorus.seats+i;
        if (p->rest) p->rest--;
        else if (p->due>-10000) p->due--;
        if (!p->rest && p->due<=overdue) {
            candidate=i;
            overdue=p->due;
        }
    }
    if (chorus.delay) chorus.delay--;
    if (chorus.gap) { chorus.gap--; return; }
    int answering=chorus.answer>=0;
    if (answering) {
        if (chorus.delay) return;
        candidate=chorus.answer;
        chorus.answer=-1;
    }
    if (candidate<0) return;
    Perch *p=chorus.seats+candidate;
    if (!available(p) || random_below(100)<pressure) {
        p->due=180+random_below(350)+pressure*15;
        chorus.gap=80+pressure*4;
        return;
    }
    int duration=sing(p->bird,0,p);
    p->rest=duration+265+random_below(640);
    int base=rest_length(panel.knob[CALL_RATE]);
    p->due=(base*p->tempo/100)*(65+random_below(81))/100;
    // A few overlapping phrases, then a collective pause. A busy soundscape
    // lengthens the gaps without moving the birds to new perches.
    chorus.gap=160+random_below(340)+pressure*9;
    if (!answering) invite(candidate,duration);
    if (++chorus.phrases>=3 && chorus.answer<0 && random_below(100)<45) {
        chorus.gap+=duration+base/4+random_below(900);
        chorus.phrases=0;
    }
}
