/* Hourglass screensaver + clock. Top screen (fb0) = upper bulb, bottom (fb1) =
 * lower bulb. Sand level tracks the real minutes/seconds past the hour, so it
 * empties over an hour and resets on the hour. A fast grain stream through the
 * neck keeps it obviously "falling" at a glance.
 * LEDs: buttons 1-7 start amber. Every 1/7 of an hour the topmost one goes out and
 * falls to the lowest free button (14, then 13, ...). All refill on the hour.
 * Optional argument = speed-up for a demo, e.g. "hourglass.arm 60" runs an hour in
 * a minute, starting full. No argument = follow the clock.
 * Any button exits. Build: arm-linux-gnueabi-gcc -O2 -march=armv5te -static -fcommon -w
 *   src/hourglass.c kem_led/kem_led.c -lm -o bin/hourglass.arm  (preview: gcc -DHOST_BUILD [frac]) */
#include "gfx.h"
#include "saver.h"
#include <stdlib.h>
#include <math.h>
#include <time.h>
#define PW 320
#define PH 480
#define CX 160
#define HALF 132
#define NECK 9
#define NGRAIN 26
static uint16_t GLASS,SAND,GRAIN,BG;
static float g_frac=0.0f;              /* 0 = top full, 1 = top empty */
static float pile_world;               /* world-y of the bottom pile surface */
static struct { float y,x; } grain[NGRAIN];
static int seeded=0;
static float g_speed=0,g_demo=0;       /* demo speed-up (0 = real clock), demo seconds */
#define FALL_STEP 0.15f                /* seconds per button while a light falls */
static int led_k=-1;                   /* lights fallen so far this hour, 0-6 */
static float fall_t=99;                /* seconds since the last one let go */

/* top bulb (fb0): wide at y=56, narrows to neck at y=478 */
static int hw_top(int y){ return NECK + (HALF-NECK)*(478-y)/(478-56); }
/* bottom bulb (fb1 local y): neck at y=2, wide at y=424 */
static int hw_bot(int y){ return NECK + (HALF-NECK)*(y-2)/(424-2); }

static void seed(void){ for(int i=0;i<NGRAIN;i++){ grain[i].y=460+rand()%60; grain[i].x=CX-5+rand()%11; } seeded=1; }
static void update(float dt){
    if(!seeded) seed();
#ifndef HOST_BUILD
    if(g_speed>0){ g_demo+=dt*g_speed; while(g_demo>=3600)g_demo-=3600; g_frac=g_demo/3600.0f; }
    else { time_t now=time(0); g_frac=(now%3600)/3600.0f; }   /* fraction of the real hour */
#endif
    float y_surf_top = 56 + (478-56)*g_frac;          /* top sand surface (fb0) */
    float y_pile     = 424 - (424-2)*g_frac;          /* bottom pile surface (fb1 local) */
    pile_world = 480 + y_pile;
    (void)y_surf_top;
    int k=(int)(g_frac*7); if(k>6)k=6;
    fall_t+=dt;
    if(led_k>=0&&k==led_k+1) fall_t=0;
    else if(k!=led_k) fall_t=99;                       /* start-up or new hour: no fall */
    led_k=k;
    for(int i=0;i<NGRAIN;i++){
        grain[i].y += 620*dt;                          /* fast, always visibly falling */
        if(grain[i].y > pile_world){ grain[i].y = 460 + (rand()%40); grain[i].x=CX-5+rand()%11; }
    }
}
static void fill_bulb(Canvas*c,int top,float frac){
    if(top){ int ys=(int)(56+(478-56)*frac); for(int y=ys;y<=478;y++){ int h=hw_top(y); gfx_hline(c,CX-h,CX+h,y,SAND); } }
    else   { int yp=(int)(424-(424-2)*frac); for(int y=yp;y<=424;y++){ int h=hw_bot(y); gfx_hline(c,CX-h,CX+h,y,SAND); } }
}
static void glass_edges(Canvas*c,int top){
    if(top){ for(int y=56;y<=478;y++){ int h=hw_top(y); gfx_vline(c,CX-h,y,y+1,GLASS); gfx_vline(c,CX+h,y,y+1,GLASS);} gfx_hline(c,CX-HALF,CX+HALF,56,GLASS); }
    else   { for(int y=2;y<=424;y++){ int h=hw_bot(y); gfx_vline(c,CX-h,y,y+1,GLASS); gfx_vline(c,CX+h,y,y+1,GLASS);} gfx_hline(c,CX-HALF,CX+HALF,424,GLASS); }
}
static void render(Canvas*c,int screen){
    gfx_clear(c,BG);
    if(screen==0){ fill_bulb(c,1,g_frac); glass_edges(c,1); }
    else         { fill_bulb(c,0,g_frac); glass_edges(c,0); }
    for(int i=0;i<NGRAIN;i++){
        float wy=grain[i].y;
        if(screen==0 && wy<480){ int y=(int)wy; gfx_fillrect(c,(int)grain[i].x-1,y,3,4,GRAIN); }
        if(screen==1 && wy>=480){ int y=(int)(wy-480); gfx_fillrect(c,(int)grain[i].x-1,y,3,4,GRAIN); }
    }
}
static void leds(unsigned char*st){
    int land=14-led_k, at=7+(int)(fall_t/FALL_STEP);   /* 0-based: 7 = button 8 */
    for(int i=led_k;i<7;i++) st[i]=3;                  /* still in the top bulb */
    for(int i=land+1;i<14;i++) st[i]=3;                /* already landed */
    if(led_k>0) st[at<land?at:land]=3;                 /* falling, or just landed */
}
static void set_colors(void){ GLASS=rgb565(150,180,210); SAND=rgb565(228,186,92); GRAIN=rgb565(248,214,120); BG=rgb565(10,10,16); }
#ifdef HOST_BUILD
#include <stdio.h>
int main(int argc,char**argv){
    set_colors(); srand(3); g_frac=argc>1?atof(argv[1]):0.4f; seed();
    Canvas t=canvas_new(PW,PH),b=canvas_new(PW,PH);
    for(int f=0;f<70;f++){ update(0.04f);
        render(&t,0);render(&b,1);
        char fn[64]; snprintf(fn,sizeof fn,"/tmp/hg_t_%03d.raw",f); gfx_save_raw(&t,fn);
        snprintf(fn,sizeof fn,"/tmp/hg_b_%03d.raw",f); gfx_save_raw(&b,fn); }
    printf("hourglass frac=%.2f\n",g_frac); return 0;
}
#else
int main(int argc,char**argv){ if(argc>1)g_speed=atof(argv[1]); set_colors(); srand((unsigned)saver_now_ms()); seed(); return saver_run(update,render,leds); }
#endif
