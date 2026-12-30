/* Bat colony screensaver -- a night tree. The trunk runs down the right edge;
 * branches reach left at button heights. Now and then a red bat flutters in and
 * hangs from a branch; the button beside that branch glows red while it roosts.
 * Ties back to the DG-bat splash. Any button exits.
 * Build: arm-linux-gnueabi-gcc -O2 -march=armv5te -static -fcommon -w src/batcolony.c kem_led/kem_led.c -lm
 *   -o bin/batcolony.arm   (preview: gcc -DHOST_BUILD) */
#include "gfx.h"
#include "saver.h"
#include <stdlib.h>
#include <math.h>
#define PW 320
#define PH 480
#define WORLDH 960
#define NBR 6
#define NBAT 6
enum { B_EMPTY=0, B_FLYIN, B_HANG, B_FLYOUT };
static const int  BR_BTN[NBR]={2,4,6,9,11,13};     /* 1-based buttons w/ branches */
static const int  BR_TIPX[NBR]={150,118,168,128,160,138};
static float      BR_Y[NBR];                        /* world y of each branch */
static uint16_t SKY,TRUNK,BARK,BATC,MOON,STAR;
typedef struct { int st, br; float x,y,tx,ty,flap,sway,t; } Bat;
static Bat bat[NBAT];
static float g_t=0, spawn_t=0;
static int seeded=0;

static float btn_worldy(int b1){ return (b1<=7)?(b1-0.5f)*PH/7.0f : PH+(b1-8+0.5f)*PH/7.0f; }
static int branch_free(int br){ for(int i=0;i<NBAT;i++) if(bat[i].st!=B_EMPTY&&bat[i].st!=B_FLYOUT&&bat[i].br==br) return 0; return 1; }
static void spawn(void){
    int frees[NBR],nf=0; for(int b=0;b<NBR;b++) if(branch_free(b)) frees[nf++]=b;
    if(!nf) return; int slot=-1; for(int i=0;i<NBAT;i++) if(bat[i].st==B_EMPTY){slot=i;break;}
    if(slot<0) return;
    int br=frees[rand()%nf];
    Bat*b=&bat[slot]; b->st=B_FLYIN; b->br=br;
    b->tx=BR_TIPX[br]; b->ty=BR_Y[br]+12;              /* hang just under the tip */
    b->x=(rand()&1)?-20:PW+20; b->y=BR_Y[br]-120-(rand()%160);
    b->flap=0; b->sway=(rand()%628)/100.0f; b->t=6+rand()%10;
}
static void seed(void){
    for(int b=0;b<NBR;b++) BR_Y[b]=btn_worldy(BR_BTN[b]);
    for(int i=0;i<NBAT;i++) bat[i].st=B_EMPTY;
    /* start with two already roosting */
    bat[0].st=B_HANG; bat[0].br=1; bat[0].x=BR_TIPX[1]; bat[0].y=BR_Y[1]+12; bat[0].t=9;
    bat[1].st=B_HANG; bat[1].br=4; bat[1].x=BR_TIPX[4]; bat[1].y=BR_Y[4]+12; bat[1].t=12;
    seeded=1;
}
static void update(float dt){
    if(!seeded) seed();
    g_t+=dt; spawn_t-=dt; if(spawn_t<=0){ spawn(); spawn_t=2.0f+rand()%3; }
    for(int i=0;i<NBAT;i++){ Bat*b=&bat[i]; if(b->st==B_EMPTY)continue;
        b->flap+=dt*16; b->sway+=dt*2;
        if(b->st==B_FLYIN){
            float dx=b->tx-b->x, dy=b->ty-b->y, d=sqrtf(dx*dx+dy*dy);
            /* land when this step would reach the tip: a fixed distance gets overshot at
             * low frame rates, and the bat then flaps at the branch forever */
            if(d<=150*dt+2){ b->st=B_HANG; b->x=b->tx; b->y=b->ty; }
            else { float s=150*dt/d; b->x+=dx*s*(1+0.0f); b->y+=dy*s; b->x+=sinf(b->flap*0.5f)*2; }
        } else if(b->st==B_HANG){
            b->t-=dt; if(b->t<=0){ b->st=B_FLYOUT; b->tx=(rand()&1)?-30:PW+30; b->ty=b->y-80-(rand()%120); }
        } else if(b->st==B_FLYOUT){
            float dx=b->tx-b->x, dy=b->ty-b->y, d=sqrtf(dx*dx+dy*dy);
            if(d<=170*dt+2||b->x<-25||b->x>PW+25) b->st=B_EMPTY;
            else { float s=170*dt/d; b->x+=dx*s; b->y+=dy*s; }
        }
    }
}
static void wing(Canvas*c,int x0,int y0,int x1,int y1,uint16_t col){ /* thin wing line */
    int dx=abs(x1-x0),dy=abs(y1-y0),sx=x0<x1?1:-1,sy=y0<y1?1:-1,e=dx-dy;
    for(;;){ gfx_fillrect(c,x0-1,y0,2,2,col); if(x0==x1&&y0==y1)break; int e2=2*e; if(e2>-dy){e-=dy;x0+=sx;} if(e2<dx){e+=dx;y0+=sy;} }
}
static void draw_bat(Canvas*c,int cx,int cy,float flap,int hanging){
    int w = hanging? 10 : (int)(12+sinf(flap)*5);      /* wing spread */
    int yb= hanging? 4 : (int)(sinf(flap)*4);
    gfx_fillrect(c,cx-2,cy-2,4,6,BATC);                 /* body */
    wing(c,cx-2,cy-1,cx-w,cy-yb,BATC); wing(c,cx-w,cy-yb,cx-w+3,cy+3,BATC);
    wing(c,cx+2,cy-1,cx+w,cy-yb,BATC); wing(c,cx+w,cy-yb,cx+w-3,cy+3,BATC);
}
static void render(Canvas*c,int screen){
    gfx_clear(c,SKY);
    if(screen==0){ /* moon + stars up top */
        for(int dy=-22;dy<=22;dy++){int xw=(int)sqrtf((float)(22*22-dy*dy)); gfx_hline(c,46-xw,46+xw,60+dy,MOON);}
    }
    for(int i=0;i<40;i++){ int sx=(i*53+screen*17)%300+6, sy=(i*97+screen*31)%460+6; if((i+screen)%3==0) gfx_fillrect(c,sx,sy,2,2,STAR); }
    gfx_fillrect(c,304,0,16,PH,TRUNK);                  /* trunk on the right */
    float yoff=screen*PH;
    for(int b=0;b<NBR;b++){ int sy=(int)(BR_Y[b]-yoff); if(sy<-20||sy>PH+20)continue;
        for(int t=0;t<4;t++) wing(c,304,sy+t-1,BR_TIPX[b],sy+t,BARK);   /* branch */
        gfx_fillrect(c,BR_TIPX[b]-2,sy,3,8,BARK);                        /* tip nub */
    }
    for(int i=0;i<NBAT;i++){ Bat*b=&bat[i]; if(b->st==B_EMPTY)continue;
        float wy=b->y, sx=b->x; if(b->st==B_HANG) sx+=sinf(b->sway)*4;
        if(wy>=yoff && wy<yoff+PH) draw_bat(c,(int)sx,(int)(wy-yoff),b->flap,b->st==B_HANG);
    }
}
static void leds(unsigned char*st){
    for(int i=0;i<NBAT;i++) if(bat[i].st==B_HANG) st[BR_BTN[bat[i].br]-1]=2; /* red */
}
static void set_colors(void){ SKY=rgb565(6,8,22); TRUNK=rgb565(55,38,24); BARK=rgb565(80,56,34);
    BATC=rgb565(210,40,40); MOON=rgb565(230,228,200); STAR=rgb565(120,120,150); }
#ifdef HOST_BUILD
#include <stdio.h>
int main(void){
    set_colors(); srand(9); seed(); spawn_t=0.5f;
    Canvas t=canvas_new(PW,PH),b=canvas_new(PW,PH);
    for(int f=0;f<90;f++){ update(0.07f);
        render(&t,0);render(&b,1);
        char fn[64]; snprintf(fn,sizeof fn,"/tmp/bat_t_%03d.raw",f); gfx_save_raw(&t,fn);
        snprintf(fn,sizeof fn,"/tmp/bat_b_%03d.raw",f); gfx_save_raw(&b,fn); }
    printf("bats done\n"); return 0;
}
#else
int main(void){ set_colors(); srand((unsigned)saver_now_ms()); seed(); return saver_run(update,render,leds); }
#endif
