/* Frogger for the KEM -- homemade dual-screen game.
 *   fb0 (top screen)   = HOME + RIVER + MEDIAN   (rows 0-6)
 *   fb1 (bottom screen)= ROAD + START            (rows 7-12)
 * Hop up through the road, across the river on logs, into a home bay. Fill all
 * five bays to win; lose all lives = game over. Logs carry you; cars and water kill.
 *
 * Controls (per-screen d-pads, tune the table below if you like):
 *   left column : 2=UP 5=DOWN 3=LEFT 4=RIGHT      right column: 11=UP 14=DOWN 12=LEFT 13=RIGHT
 *   Page-2 (516) quits;  Page-1 (517) restarts after game over.
 * The control buttons light up green via ledctl.
 *
 * Build: arm-linux-gnueabi-gcc -O2 -march=armv5te -static -fcommon -w src/frogger.c -lm -o bin/frogger.arm
 *   (or zig cc -target arm-linux-musleabi -mcpu=arm926ej_s -Os -std=gnu99 -static -s, like the others)
 * Preview on a PC: gcc -DHOST_BUILD, writes frog0.raw + frog1.raw.
 * argv[2] = KEYMAP_GAME (button codes 1..14). */
#include "gfx.h"
#include "frogger_core.h"
#include <time.h>
#include <string.h>
#define PW 320
#define PH 480
#define LANE_H 68
#define LEDCTL "/var/volatile/flash/kem/bin/ledctl"
#define Q_CODE 516
#define NEW_CODE 517
static uint16_t WATER,LOG_C,ROAD,CAR1,CAR2,SAFE,HOMEBG,BAY,FROG,FROGD,WHT,LBL,RED;

/* button index (0-based: btn1..btn14) -> hop direction, -1 = none */
static const int DIR_BTN[14]={ -1, HOP_UP, HOP_LEFT, HOP_RIGHT, HOP_DOWN, -1, -1,
                               -1, -1, -1, HOP_UP, HOP_LEFT, HOP_RIGHT, HOP_DOWN };
static int dir_code[1024];   /* input code -> direction */

static uint16_t car_color(int r){ return (r&1)?CAR1:CAR2; }

static void draw_frog(Canvas*c,int cx,int cy,uint16_t col){
    gfx_fillrect(c,cx-FROG_W/2,cy-FROG_W/2,FROG_W,FROG_W,col);
    gfx_fillrect(c,cx-FROG_W/2-3,cy-3,4,6,col);      /* little legs */
    gfx_fillrect(c,cx+FROG_W/2-1,cy-3,4,6,col);
    gfx_fillrect(c,cx-5,cy-FROG_W/2-2,3,3,WHT);      /* eyes */
    gfx_fillrect(c,cx+3,cy-FROG_W/2-2,3,3,WHT);
}

/* draw one screen: s=0 -> rows 0..6, s=1 -> rows 7..12 */
static void render(Canvas*c,int s,const Frog*f){
    gfx_clear(c,rgb565(8,8,14));
    int r0=s*FR_TOPROWS, r1=(s==0)?FR_TOPROWS-1:NLANES-1;
    for(int r=r0;r<=r1;r++){
        int y=(r-r0)*LANE_H; const Lane*L=&f->lane[r];
        uint16_t bg = L->type==L_RIVER?WATER : L->type==L_ROAD?ROAD :
                      L->type==L_HOME?HOMEBG : SAFE;
        gfx_fillrect(c,0,y,PW,LANE_H,bg);
        if(L->type==L_HOME){
            for(int b=0;b<HOMES;b++){
                int bx=b*PW/HOMES+8, bw=PW/HOMES-16;
                gfx_fillrect(c,bx,y+8,bw,LANE_H-16, f->home[b]?SAFE:BAY);
                if(f->home[b]) draw_frog(c,bx+bw/2,y+LANE_H/2,FROGD);
            }
        } else {
            for(int i=0;i<L->n;i++){
                int ex=(int)L->e[i].x;
                uint16_t col = L->type==L_ROAD?car_color(r):LOG_C;
                gfx_fillrect(c,ex,y+10,L->ew,LANE_H-20,col);
                /* wrap draw if it straddles the edge */
                if(ex+L->ew>PW) gfx_fillrect(c,ex-(PW+L->ew),y+10,L->ew,LANE_H-20,col);
                if(ex<0)        gfx_fillrect(c,ex+(PW+L->ew),y+10,L->ew,LANE_H-20,col);
            }
        }
        gfx_hline(c,0,PW,y,rgb565(0,0,0));
    }
    if(f->frow>=r0 && f->frow<=r1)
        draw_frog(c,(int)f->fx,(f->frow-r0)*LANE_H+LANE_H/2,FROG);
    /* HUD on the top screen */
    if(s==0){
        gfx_text(c,6,6,"LIVES",1,LBL); gfx_number(c,48,6,f->lives,1,WHT);
        gfx_text(c,PW-88,6,"SCORE",1,LBL); gfx_number(c,PW-44,6,f->score,1,WHT);
        if(f->state==ST_DEAD){ gfx_text(c,34,200,"GAME OVER",3,RED); gfx_text(c,78,250,"PG1 RETRY",2,WHT); }
        if(f->state==ST_WIN){  gfx_text(c,54,200,"YOU WIN!",3,FROG); gfx_text(c,78,250,"PG1 AGAIN",2,WHT); }
    }
}

static void set_colors(void){
    WATER=rgb565(20,45,130); LOG_C=rgb565(120,75,35); ROAD=rgb565(38,38,46);
    CAR1=rgb565(235,205,45); CAR2=rgb565(230,70,60); SAFE=rgb565(28,120,46);
    HOMEBG=rgb565(14,16,26); BAY=rgb565(26,70,40); FROG=rgb565(70,225,90);
    FROGD=rgb565(40,150,60); WHT=rgb565(240,240,250); LBL=rgb565(150,150,175);
    RED=rgb565(230,60,60);
}
#ifdef HOST_BUILD
#include <stdio.h>
int main(void){
    set_colors();
    Frog f; fr_init(&f);
    f.home[0]=1; f.home[2]=1;            /* show a couple filled bays */
    f.frow=9; f.fx=150; f.score=37;      /* frog mid-road */
    for(int k=0;k<40;k++) fr_step(&f,0.05f);   /* move obstacles a bit */
    Canvas c=canvas_new(PW,PH);
    render(&c,0,&f); gfx_save_raw(&c,"frog0.raw");
    render(&c,1,&f); gfx_save_raw(&c,"frog1.raw");
    printf("frogger preview written\n"); return 0;
}
#else
#include <fcntl.h>
#include <unistd.h>
#include <linux/input.h>
_Static_assert(sizeof(struct input_event)==16,"input_event must match the KEM kernel");
static void led(const char*s){ char c[160]; snprintf(c,sizeof c,"%s %s",LEDCTL,s); int rc=system(c); (void)rc; }
static long now_ms(void){ struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return (long)t.tv_sec*1000+t.tv_nsec/1000000; }
int main(int argc,char**argv){
    for(int i=0;i<1024;i++)dir_code[i]=-1;
    if(argc>2){int idx=0;const char*p=argv[2];while(*p&&idx<14){int kc=atoi(p);
        if(kc>=0&&kc<1024&&DIR_BTN[idx]>=0)dir_code[kc]=DIR_BTN[idx];
        idx++;while(*p&&*p!=',')p++;if(*p==',')p++;}}
    set_colors();
    int evfd=open("/dev/input/event0",O_RDONLY|O_NONBLOCK);
    FB fb0,fb1; int h0=(fb_open(&fb0,"/dev/fb0")==0),h1=(fb_open(&fb1,"/dev/fb1")==0);
    static uint16_t pa[PW*PH],pb[PW*PH];
    Canvas ca={PW,PH,pa},cb={PW,PH,pb};
    Frog f; fr_init(&f);
    /* light the control buttons green */
    led("2 green 3 green 4 green 5 green 11 green 12 green 13 green 14 green");
    long prev=now_ms();
    for(;;){
        struct input_event ev;
        while(evfd>=0&&read(evfd,&ev,sizeof ev)==(int)sizeof ev){
            if(ev.type!=EV_KEY||ev.value!=1)continue;
            if(ev.code==Q_CODE){ led("off"); return 0; }
            if(ev.code==NEW_CODE){ if(f.state!=ST_PLAY) fr_init(&f); continue; }
            int d=(ev.code<1024)?dir_code[ev.code]:-1;
            if(d>=0) fr_hop(&f,d);
        }
        long t=now_ms(); float dt=(t-prev)/1000.0f; if(dt>0.1f)dt=0.1f; prev=t;
        fr_step(&f,dt);
        render(&ca,0,&f); render(&cb,1,&f);
        if(h0)fb_blit(&fb0,&ca); if(h1)fb_blit(&fb1,&cb);
        struct timespec ts={0,25000000L}; nanosleep(&ts,0);   /* ~40 fps */
    }
}
#endif
