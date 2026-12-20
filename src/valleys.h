// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

// All terrain ends above the nameplate. Leave the middle open for the bird.
static void slope(int y,int amplitude,uint32_t phase,int fill,int rim)
{
    for (int x=0;x<240;x++) {
        int top=y+(wave_at(phase+x*17000000u)*amplitude>>15);
        rect(x,top,1,138-top,fill);
        rect(x,top,1,1,rim);
    }
}

static void meadow(const Palette *p,uint32_t t)
{
    int rose=tint(p->far,RGB(0xff5461),18);
    int blush=tint(rose,PAPER,15);
    slope(84,12,0,p->far,p->haze);
    slope(94,12,2000000000u,p->near,p->near);
    slope(115,10,3800000000u,INK,tint(p->near,INK,12));

    // A low bough reaching over a field of poppies.
    SHAPE(0,98,INK,0,30, 35,-12,0,-62, -2,-25,-11,30);
    SHAPE(0,74,INK,0,-1, 26,-8,44,-26, 28,-3,0,10);
    CURVE(0,73,p->near,0,4,20,-3,39,-20);
    CURVE(0,71,INK,21,-5,20,-26,29,-36);
    for (int i=0;i<58;i++) {
        int x=i*43%69-7,y=46+(i*i*7+i*3)%23-x/6-(x-30)*(x-30)/210;
        oval(x,y,6+i%5,5+i%3,i%3?rose:p->near);
    }
    for (int i=0;i<80;i++) {
        int x=i*43%69-7,y=43+(i*i*7+i*3)%23-x/6-(x-30)*(x-30)/210;
        oval(x,y,1+i%3,1+i%2,i%5?blush:PAPER);
    }
    for (int i=0;i<14;i++) {
        int x=(int)((t/105+i*37)%275)-35;
        int y=51+(t/148+i*23)%45;
        stroke(x,y,x+2,y-1,blush);
    }
    for (int i=0;i<7;i++) {
        int x=191+i*8;
        cypress(x,75+i*2,9+i*13%18,p->near);
    }
    for (int i=0;i<72;i++) {
        int x=(i*83+i*i*7)%240,y=97+(i*29+i*i*3)%38;
        int h=4+i%11;
        if (y>109) {
            int stem=tint(MINT,INK,14);
            stroke(x,y+3,x-2,y-h,stem);
            stroke(x,y,x+4,y-4,stem);
        }
        int r=y>109?2+i%2:1;
        oval(x-2,y-h,r,r,i%4?rose:blush);
        rect(x-2,y-h,1,1,GOLD);
    }
}

static void grove(const Palette *p,uint32_t t)
{
    int mid=tint(p->near,INK,12);
    // Pale, closely spaced trunks recede towards a clearing in the canopy.
    for (int i=0;i<23;i++) {
        int x=i*73%240;
        int h=46+i*7%24;
        if (x>103 && x<175) continue;
        int c=i<13?p->far:p->near;
        rect(x,h,3+i%4,116-h,c);
        stroke(x,h+32,x+12,h+14,c);
        cypress(x+1,h+27,30+i%12,c);
    }
    slope(97,9,0,mid,mid);
    for (int i=0;i<6;i++) {
        int x=i<3?i*24:237-(i-3)*21;
        int c=i%2?mid:INK;
        SHAPE(x,101,c,-15,18,-4,-5,-6,-67, 5,-73,6,-64,2,-6,15,18);
        SHAPE(x,54,c,0,7,-10,1,-24,-13, -13,5,0,14);
        SHAPE(x,41,c,0,9, 11,2,26,-7, 12,7,0,15);
        CURVE(x,90,p->near,-4,-29,-2,-10,-7,19);
        for (int j=0;j<19;j++) {
            int u=(i*11+j*41)%62-30;
            oval(x+u,39+(j*7+i*11)%17,6+j%6,5+j%4,j%4?c:mid);
        }
    }
    slope(113,7,1600000000u,INK,mid);
    for (int i=0;i<16;i++) {
        int x=i*71%240,y=121+i*5%12;
        for (int j=0;j<6;j++) {
            int d=i%3?1:-1,u=x+j*2*d, v=y-j*3;
            stroke(u,v,u+3*d,v-4,mid);
            stroke(u,v,u-d,v-6,mid);
            stroke(u,v,u+6*d,v-1,mid);
        }
    }
    // Motes move independently of the sound engine's random generator.
    for (int i=0;i<17;i++) {
        int x=9+i*73%220+(wave_at(t*410000u+i*357172901u)>>12);
        int y=65+i*19%55+(wave_at(t*870000u+i*143314821u)>>12);
        int a=16+(wave_at(t*1600000u+i*367411123u)>>11);
        int c=screen[y*240+x];
        oval(x,y,2,2,tint(c,GOLD,a/3));
        rect(x,y,1,1,tint(c,PAPER,a));
    }
}

static void desert(const Palette *p)
{
    int clay=tint(p->far,RGB(0xf38a43),16);
    int shadow=tint(p->near,INK,12);
    // Sandstone tables with stepped, fluted faces above the dunes.
    static const uint8_t mesas[][3]={{1,53,39},{47,63,11},{73,81,24},
        {152,77,32},{201,47,15},{221,36,28}};
    for (int i=0;i<6;i++) {
        int x=mesas[i][0],y=mesas[i][1],w=mesas[i][2];
        int c=i==2 || i==3?p->far:tint(p->near,clay,9);
        for (int j=0;j<107-y;j++) {
            int d=j/7+(j>22?(j-22)*2/3:0)+(wave_at(j*372143765u)>>15);
            rect(x-d,y+j,w+2*d,1,c);
            rect(x+w*2/3-j/6,y+j,w/3+d+j/6,1,shadow);
            if ((j+i)%13<2) rect(x-d,y+j,w/3+d,1,clay);
        }
        for (int j=0;j<w;j++) {
            int h=1+((j/5+i)*7)%5;
            rect(x+j,y-h,1,h+1,j>w*2/3?shadow:c);
            rect(x+j,y-h,1,1,clay);
        }
        stroke(x+w/2,y+6,x+w/2-6,y+24,shadow);
    }
    slope(92,9,1400000000u,clay,p->haze);
    slope(102,9,3300000000u,p->near,clay);
    slope(115,10,1500000000u,shadow,p->far);
    slope(126,9,3900000000u,INK,shadow);
    for (int i=0;i<25;i++) {
        int x=i*79%233,y=106+i*13%19;
        stroke(x,y,x+4+i%5,y+1,p->near);
    }
}

static void falls(const Palette *p,uint32_t t)
{
    int rock=tint(p->near,INK,14),foam=tint(p->haze,MINT,19);
    slope(77,9,1600000000u,p->far,p->haze);
    slope(93,11,190000000u,p->near,p->far);
    for (int i=0;i<22;i++) {
        int x=65+i*41%119;
        cypress(x,105,10+i*17%20,rock);
    }
    for (int i=0;i<2;i++) {
        int x=i?182:0,y=i?73:58,w=i?58:77;
        rect(x,y,w,114-y,rock);
        for (int j=0;j<12;j++) {
            int u=x+j*w/12,h=y-j*13%9;
            cypress(u,h,6+(j*7)%17,p->near);
            rect(u,h,7,107-h,j%2?p->near:rock);
            oval(u,h,6,3,p->near);
        }
        int u=i?191:34;
        for (int j=0;j<25;j++) {
            int a=u+j,v=y+j%3;
            rect(a,v,1,114-v,j%7<2?foam:p->water);
            int start=v+(t/42+j*31)%(111-v);
            rect(a,start,1,5,foam);
        }
        for (int j=0;j<7;j++) {
            int a=i?235-j*4:j*4,h=63+j*6+i*8;
            rect(a,h,8,117-h,INK);
            oval(a+3,h,5,3,p->near);
        }
    }
    for (int y=110;y<138;y++) rect(0,y,240,1,tint(p->water,INK,y-106));
    for (int i=0;i<24;i++) {
        int x=(i%2?189:27)+i*17%41;
        int h=4+(wave_at(t*1700000u+i*1383109271u)>>14);
        oval(x,111+i%3,6,h,foam);
        rect(x-3,117+i%9,11,1,p->water);
    }
    for (int i=0;i<12;i++) {
        int x=i*71%240;
        oval(x,129+i%5,14,6,INK);
        oval(x,126+i%5,9,2,rock);
    }
    sprig(2,119,1);
    sprig(238,123,-1);
}

static void summits(const Palette *p,uint32_t t)
{
    int snow=tint(p->haze,PAPER,15);
    static const uint8_t peaks[][3]={{87,65,51},{149,54,58},{225,62,65},
        {21,34,65},{188,61,55},{235,45,43}};
    for (int i=0;i<6;i++) {
        int x=peaks[i][0],y=peaks[i][1],w=peaks[i][2];
        for (int j=-w;j<=w;j++) {
            int d=j<0?-j:j;
            int top=y+d*(110-y)/w+(wave_at(j*251345137u)>>14);
            int sun=j<0;
            int c=i<3?p->far:p->near;
            int base=sun?c:tint(c,INK,13);
            rect(x+j,top,1,114-top,base);
            int cap=21-d+(wave_at(j*411216123u)>>13);
            int ridge=(wave_at(j*754106233u)>>13)+5;
            if (d<w/2) rect(x+j,top,1,ridge*3,tint(base,snow,6));
            if (cap>0) rect(x+j,top,1,cap+ridge,sun?snow:tint(snow,c,20));
        }
    }
    slope(104,10,3000000000u,p->near,snow);
    slope(119,10,900000000u,INK,p->near);
    for (int i=0;i<15;i++) {
        int x=i%2?239-i*4:i*4;
        int h=(17-i)*2+i*5%7;
        for (int k=0;k<h;k++) {
            int w=(k+k%8)/6;
            rect(x-w,129-h+k,2*w+1,1,INK);
        }
    }
    for (int i=0;i<55;i++) {
        int x=(i*71+t/175)%240,y=36+(i*37+t/97)%89;
        rect(x,y,1+i%2,1,snow);
    }
}

static void cloud_sea(const Palette *p,uint32_t t)
{
    // The bases of the stone pillars dissolve into successively closer fog.
    int fog=tint(p->haze,p->sky,17);
    static const uint8_t stones[][3]={{10,59,16},{60,48,9},{87,73,11},
        {149,68,13},{196,57,8},{233,46,21},{29,50,13},{212,76,15}};
    for (int y=87;y<110;y++)
        rect(0,y,240,1,tint(p->haze,fog,(y-87)*32/22));
    for (int i=0;i<8;i++) {
        int x=stones[i][0],y=stones[i][1],w=stones[i][2];
        int c=i<5?p->far:i==5?p->near:INK;
        int end=i<5?98:112;
        if (i>=5) {
            CURVE(x,y,c,0,4,9,-7,-6,-10);
            oval(x-5,y-10,10,3,c);
            oval(x+5,y-7,7,2,c);
        }
        for (int j=y;j<end;j++) {
            int d=w/2+(j-y)/6+(wave_at((j+i*5)*312698271u)>>15);
            int fade=(j-y)*32/(end-y);
            rect(x-d,j,2*d,1,tint(c,fog,fade));
            rect(x-d,j,d/2,1,tint(p->near,fog,fade));
            if (j-y>8) rect(x+d/3,j,2,1,tint(c,fog,fade*7/8));
        }
    }
    for (int i=0;i<12;i++) {
        int x=(int)((t/125+i*73)%330)-90,y=72+i*19%37;
        SHAPE(x,y,fog,0,0,35,-3,51,-3,60,-3,90,0);
    }
    for (int y=109;y<138;y++) rect(0,y,240,1,tint(fog,INK,y-106));
    SHAPE(0,137,INK,0,-38,22,-31,36,-16,47,-4,69,0, 37,0,0,0);
    SHAPE(239,137,INK,0,-29,-18,-16,-60,0,-30,0,0,0);
}

static void landscape(int scene,uint32_t t,const Light *l)
{
    const Palette *p=&l->colour;
    horizon(p);
    sky(scene,t,l);
    switch (scene) {
    case QUEST:
        lake(scene,t,l,1);
        shore(scene,0);
        shore(scene,1);
        break;
    case LOVE: meadow(p,t); break;
    case KNOWLEDGE: grove(p,t); break;
    case DETACHMENT: desert(p); break;
    case UNITY: falls(p,t); break;
    case WONDER: summits(p,t); break;
    case VANISHING: cloud_sea(p,t); break;
    }
    rect(0,138,240,18,INK);
}
