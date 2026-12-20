// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

// Small Roman capitals for the species plates. Eleven rows, top to bottom,
// with the leftmost stem in the most significant used bit of each row.
typedef struct { uint8_t width; uint16_t row[11]; } Capital;
static const Capital roman[]={
    {9,{16,16,40,40,40,68,124,68,130,130,455}},
    {8,{252,66,66,66,68,124,66,65,65,66,252}},
    {8,{61,67,129,128,128,128,128,128,129,66,60}},
    {9,{504,132,130,129,129,129,129,129,130,132,504}},
    {7,{127,33,32,34,34,62,34,34,32,33,127}},
    {7,{127,33,32,34,34,62,34,34,32,32,112}},
    {9,{122,134,258,256,256,256,271,258,258,134,120}},
    {9,{455,130,130,130,130,254,130,130,130,130,455}},
    {3,{7,2,2,2,2,2,2,2,2,2,7}},
    {6,{7,2,2,2,2,2,2,2,34,34,28}},
    {9,{463,132,136,144,160,224,144,136,132,130,455}},
    {7,{112,32,32,32,32,32,32,32,33,33,127}},
    {11,{1543,774,774,650,650,594,594,546,546,546,1847}},
    {9,{391,194,162,162,146,146,138,138,134,134,450}},
    {9,{124,130,257,257,257,257,257,257,257,130,124}},
    {8,{252,66,65,65,66,124,64,64,64,64,224}},
    {9,{124,130,257,257,257,257,257,257,281,134,125}},
    {8,{252,66,65,65,66,124,72,68,68,66,225}},
    {7,{61,67,65,64,48,12,2,1,65,97,94}},
    {9,{511,273,273,16,16,16,16,16,16,16,56}},
    {9,{455,130,130,130,130,130,130,130,130,68,56}},
    {9,{455,130,130,68,68,68,40,40,40,16,16}},
    {11,{1911,546,546,546,340,340,340,340,136,136,136}},
    {9,{455,130,68,40,40,16,40,40,68,130,455}},
    {9,{455,130,68,68,40,16,16,16,16,16,56}},
    {7,{127,65,2,4,8,8,16,32,32,65,127}},
    {4,{0,0,0,0,0,15}}, {2,{3,1,2}}, {4,{0}}
};

static const Capital *capital(char c)
{
    return roman+(c>='A' && c<='Z'?c-'A':c=='-'?26:c==39?27:28);
}

static int measure(const char *s,int n,int gap)
{
    int width=0;
    for (int i=0;i<n;i++) width+=capital(s[i])->width+gap;
    return width-gap;
}

static void title(int x,int y,const char *s,int n,int gap,int c)
{
    x-=measure(s,n,gap)/2;
    for (int k=0;k<n;k++) {
        const Capital *g=capital(s[k]);
        for (int i=0;i<11;i++)
            for (int j=0;j<g->width;j++)
                if (g->row[i]&(1<<j)) rect(x+g->width-1-j,y+i,1,1,c);
        x+=g->width+gap;
    }
}

static void species(const char *s)
{
    int n=length_of(s);
    if (measure(s,n,1)>226) {
        int split=0;
        for (int i=1;i<n;i++)
            if (s[i]==' ') split=i;
        title(120,137,s,split,1,PAPER);
        title(120,150,s+split+1,n-split-1,1,PAPER);
    } else {
        int gap=measure(s,n,2)<=218?2:1;
        title(120,144,s,n,gap,PAPER);
        int w=(240-measure(s,n,gap))/2;
        if (w>24) for (int d=-1;d<=1;d+=2) {
            star(120+d*(130-w),149,2,GOLD);
            rect(d<0?9:257-w,149,w-24,1,SLATE);
        }
    }
}
