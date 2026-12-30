/* Hourglass timer. Top screen (fb0) = upper bulb, bottom (fb1) = lower bulb. Holds
 * one hour; the time left is shown as MM:SS above the glass, and a fast grain
 * stream through the neck shows that it is running.
 * LEDs: buttons 1-7 start amber. Every 1/7 of an hour the topmost one goes out and
 * falls to the lowest free button (14, then 13, ...).
 * Buttons 1-7 set the level: 1 = full hour, 2 = 6/7 left, ... 7 = 1/7 left.
 * At 00:00 it stops, and a pair of amber lights sweeps 7+8 out to 1+14 and back
 * until a level is set or another button exits.
 * The timer keeps running after you exit (end time kept in END_FILE, RAM only). If
 * none is running, it opens with a full hour.
 * Arguments, both optional: hourglass.arm [KEYMAP_GAME] [SPEED]. SPEED 60 runs an
 * hour in about a minute for a demo and leaves the real timer alone.
 * Any other button exits. Build: arm-linux-gnueabi-gcc -O2 -march=armv5te -static -fcommon -w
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
#define HOUR 3600000                   /* ms */
static int g_el=0;                     /* ms since the glass was full; HOUR = run out */
static long long g_end=0;              /* CLOCK_MONOTONIC ms at which it runs out */
static float g_speed=0,g_demo=0;       /* demo speed-up (0 = real time), demo ms */
#define FALL_STEP 0.15f                /* seconds per button while a light falls */
static int led_k=-1;                   /* lights fallen so far, 0-6 (7 = run out) */
#define ALARM_STEP 0.099f              /* just under saver_run's 0.1 s dt cap: one step per frame */
static int al_step=0; static float al_t=0;
static float fall_t=99;                /* seconds since the last one let go */

/* top bulb (fb0): wide at y=56, narrows to neck at y=478 */
static int hw_top(int y){ return NECK + (HALF-NECK)*(478-y)/(478-56); }
/* bottom bulb (fb1 local y): neck at y=2, wide at y=424 */
static int hw_bot(int y){ return NECK + (HALF-NECK)*(y-2)/(424-2); }

static void seed(void){ for(int i=0;i<NGRAIN;i++){ grain[i].y=460+rand()%60; grain[i].x=CX-5+rand()%11; } seeded=1; }
/* Level button n (0-6): n sevenths of the hour already gone. Rounded up so that
 * exactly n lights have fallen; they jump there without the falling animation. */
static int level_ms(int n){ return (n*HOUR+6)/7; }
static void set_level(int n){ g_el=level_ms(n); led_k=n; fall_t=99; al_step=0; al_t=0; }
#ifndef HOST_BUILD
#define END_FILE "/tmp/hourglass.end"
static int key_code[7]={521,113,59,182,119,523,234};   /* buttons 1-7 */
static long long clock_ms(void){ struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t);
    return (long long)t.tv_sec*1000+t.tv_nsec/1000000; }
/* open/read/write, not fopen: that needs malloc, which Zig can't link for ARMv5 */
static void save_end(void){
    int fd=open(END_FILE,O_WRONLY|O_CREAT|O_TRUNC,0644); if(fd<0) return;
    char b[32]; int n=snprintf(b,sizeof b,"%lld\n",g_end);
    if(write(fd,b,n)!=n) unlink(END_FILE);
    close(fd);
}
static int load_end(void){                 /* 1 = a timer was already running */
    int fd=open(END_FILE,O_RDONLY); if(fd<0) return 0;
    char b[32]={0}; int n=read(fd,b,sizeof b-1); close(fd);
    g_end=n>0?atoll(b):0;
    return g_end>0&&g_end<=clock_ms()+HOUR;
}
static void start_timer(int n){            /* n sevenths already gone */
    set_level(n); g_demo=g_el;
    if(g_speed<=0){ g_end=clock_ms()+HOUR-g_el; save_end(); }
}
static int on_key(int code){
    for(int n=0;n<7;n++) if(code==key_code[n]){ start_timer(n); return 1; }
    return 0;
}
static void setup(int argc,char**argv){
    for(int i=1;i<argc;i++){
        if(!strchr(argv[i],',')){ g_speed=atof(argv[i]); continue; }
        const char*p=argv[i]; for(int n=0;n<7&&*p;n++){ key_code[n]=atoi(p); while(*p&&*p!=',')p++; if(*p)p++; } }
    if(g_speed>0||!load_end()) start_timer(0);
    saver_key=on_key;
}
#endif
static void update(float dt){
    if(!seeded) seed();
#ifndef HOST_BUILD
    if(g_speed>0){ g_demo+=dt*1000*g_speed; if(g_demo>HOUR)g_demo=HOUR; g_el=(int)g_demo; }
    else { long long left=g_end-clock_ms(); g_el=left<=0?HOUR:(int)(HOUR-left); if(g_el<0)g_el=0; }
#endif
    g_frac=g_el/(float)HOUR;
    float y_surf_top = 56 + (478-56)*g_frac;          /* top sand surface (fb0) */
    float y_pile     = 424 - (424-2)*g_frac;          /* bottom pile surface (fb1 local) */
    pile_world = 480 + y_pile;
    (void)y_surf_top;
    int k=(int)((long long)g_el*7/HOUR);
    fall_t+=dt;
    if(led_k>=0&&k==led_k+1) fall_t=0;
    else if(k!=led_k) fall_t=99;                       /* start-up: no fall */
    if(k==7){ if(led_k!=7){ al_t=0; al_step=0; }       /* the sweep starts at 7+8 */
              else if((al_t+=dt)>=ALARM_STEP){ al_t=0; al_step=(al_step+1)%12; } }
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
/* Time left as MM:SS, centred above the glass. The font has no colon, so draw one. */
static void draw_timer(Canvas*c){
    int left=(HOUR-g_el+999)/1000, s=5, x=(PW-28*s)/2, y=10; char b[8];
    snprintf(b,sizeof b,"%02d",left/60); gfx_text(c,x,y,b,s,GRAIN);
    gfx_fillrect(c,x+13*s,y+2*s,s,s,GRAIN); gfx_fillrect(c,x+13*s,y+4*s,s,s,GRAIN);
    snprintf(b,sizeof b,"%02d",left%60); gfx_text(c,x+17*s,y,b,s,GRAIN);
}
static void render(Canvas*c,int screen){
    gfx_clear(c,BG);
    if(screen==0){ fill_bulb(c,1,g_frac); glass_edges(c,1); draw_timer(c); }
    else         { fill_bulb(c,0,g_frac); glass_edges(c,0); }
    if(g_el<HOUR) for(int i=0;i<NGRAIN;i++){
        float wy=grain[i].y;
        if(screen==0 && wy<480){ int y=(int)wy; gfx_fillrect(c,(int)grain[i].x-1,y,3,4,GRAIN); }
        if(screen==1 && wy>=480){ int y=(int)(wy-480); gfx_fillrect(c,(int)grain[i].x-1,y,3,4,GRAIN); }
    }
}
static void leds(unsigned char*st){
    if(led_k==7){                                      /* run out: 7+8 ... 1+14 and back */
        int o=al_step<=6?al_step:12-al_step; st[6-o]=st[7+o]=3; return; }
    int land=14-led_k, at=7+(int)(fall_t/FALL_STEP);   /* 0-based: 7 = button 8 */
    for(int i=led_k;i<7;i++) st[i]=3;                  /* still in the top bulb */
    for(int i=land+1;i<14;i++) st[i]=3;                /* already landed */
    if(led_k>0) st[at<land?at:land]=3;                 /* falling, or just landed */
}
static void set_colors(void){ GLASS=rgb565(150,180,210); SAND=rgb565(228,186,92); GRAIN=rgb565(248,214,120); BG=rgb565(10,10,16); }
#ifdef HOST_BUILD
#include <stdio.h>
int main(int argc,char**argv){
    set_colors(); srand(3); g_el=(int)((argc>1?atof(argv[1]):0.4f)*HOUR); seed();
    Canvas t=canvas_new(PW,PH),b=canvas_new(PW,PH);
    for(int f=0;f<70;f++){ update(0.04f);
        render(&t,0);render(&b,1);
        char fn[64]; snprintf(fn,sizeof fn,"/tmp/hg_t_%03d.raw",f); gfx_save_raw(&t,fn);
        snprintf(fn,sizeof fn,"/tmp/hg_b_%03d.raw",f); gfx_save_raw(&b,fn); }
    printf("hourglass frac=%.2f\n",g_frac); return 0;
}
#else
int main(int argc,char**argv){ setup(argc,argv); set_colors(); srand((unsigned)saver_now_ms()); seed(); 
    int rc=saver_run(update,render,leds);
    if(g_el>=HOUR&&g_speed<=0) unlink(END_FILE);       /* alarm dismissed: next time starts full */
    return rc; }
#endif
