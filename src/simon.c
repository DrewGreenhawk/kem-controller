/* Simon for the KEM. Watch a growing sequence of green button-flashes, then
 * repeat it on the buttons. One wrong press = game over; your round count is
 * the score. Pads = the 14 side buttons. LEDs via ledctl; screen mirrors play.
 * Presses made while the sequence plays are ignored (Page 2 still quits).
 * Build: zig cc -target arm-linux-musleabi -mcpu=arm926ej_s -Os -std=gnu99 -static -s
 *        -o bin/simon.arm src/simon.c -lm
 * argv[2] = KEYMAP_GAME (button codes 1..14 in order). */
#include "gfx.h"
#include "simon_core.h"
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <linux/input.h>
#define PW 320
#define PH 480
#define LEDCTL "/var/volatile/flash/kem/bin/ledctl"
#define Q_CODE 516
static int codepad[1024];
static uint16_t GRN,RED,DIM,EDGE,WHT,LBL;
#ifndef HOST_BUILD
static void led(const char*s){ char c[128]; snprintf(c,sizeof c,"%s %s",LEDCTL,s); int rc=system(c); (void)rc; }
static void led_off(void){ char c[96]; snprintf(c,sizeof c,"%s off",LEDCTL); int rc=system(c); (void)rc; }
static void msleep(long ms){ struct timespec t={ms/1000,(ms%1000)*1000000L}; nanosleep(&t,0); }
#endif
/* phase: 0 watch, 1 your turn, 2 game over */
static void render(Canvas*c,int s,int round,int phase,int active){
    gfx_clear(c,rgb565(8,8,12));
    int gap=6, sh=(PH-gap*8)/7;
    for(int r=0;r<7;r++){
        int pad=s*7+r, y=gap+r*(sh+gap);
        uint16_t col=DIM; if(pad==active) col=(phase==2)?RED:GRN;
        gfx_fillrect(c,gap,y,PW-2*gap,sh,col);
        gfx_hline(c,gap,PW-gap,y,EDGE); gfx_hline(c,gap,PW-gap,y+sh,EDGE);
        gfx_vline(c,gap,y,y+sh,EDGE); gfx_vline(c,PW-gap,y,y+sh,EDGE);
    }
    gfx_text(c,112,8,"SIMON",3,WHT);
    gfx_text(c,10,8,"R",2,LBL); gfx_number(c,26,8,round,2,LBL);
    const char*msg = phase==0?"WATCH" : phase==1?"YOUR TURN" : "GAME OVER";
    gfx_text(c,90,PH-30,msg,2,phase==2?RED:rgb565(150,150,175));
}
#ifndef HOST_BUILD
static void draw(FB*f0,int h0,FB*f1,int h1,Canvas*a,Canvas*b,int round,int phase,int active){
    render(a,0,round,phase,active); render(b,1,round,phase,active);
    if(h0)fb_blit(f0,a); if(h1)fb_blit(f1,b);
}
/* The KEM's 32-bit kernel sends 16-byte events; a 64-bit time_t libc could differ. */
_Static_assert(sizeof(struct input_event)==16,"input_event must match the KEM kernel");
/* wait ms, then throw away any presses made so far; returns 1 if one was quit */
static int pause_ignoring_keys(int evfd,long ms){
    struct input_event ev; int quit=0;
    msleep(ms);
    while(read(evfd,&ev,sizeof ev)==(int)sizeof ev)
        if(ev.type==EV_KEY&&ev.value==1&&ev.code==Q_CODE)quit=1;
    return quit;
}
/* wait for next key-down; returns code, or -1 on quit */
static int wait_key(int evfd){
    struct input_event ev;
    for(;;){
        int n=read(evfd,&ev,sizeof ev);
        if(n==(int)sizeof ev && ev.type==EV_KEY && ev.value==1){
            if(ev.code==Q_CODE) return -1;
            return ev.code;
        }
        if(n<=0) msleep(8);
    }
}
int main(int argc,char**argv){
    for(int i=0;i<1024;i++)codepad[i]=-1;
    if(argc>2){int i=0;const char*p=argv[2];while(*p&&i<SIM_PADS){int kc=atoi(p);if(kc>=0&&kc<1024)codepad[kc]=i;i++;while(*p&&*p!=',')p++;if(*p==',')p++;}}
    GRN=rgb565(50,200,80);RED=rgb565(210,40,40);DIM=rgb565(26,26,36);
    EDGE=rgb565(70,70,92);WHT=rgb565(240,240,250);LBL=rgb565(150,150,175);
    int evfd=open("/dev/input/event0",O_RDONLY|O_NONBLOCK);
    FB fb0,fb1; int h0=(fb_open(&fb0,"/dev/fb0")==0),h1=(fb_open(&fb1,"/dev/fb1")==0);
    /* static, not malloc: Zig's ARMv5 malloc doesn't link (needs atomics) */
    static uint16_t pa[PW*PH],pb[PW*PH];
    Canvas ca={PW,PH,pa},cb={PW,PH,pb};
    srand((unsigned)time(0));
    SimGame g; int best=0;
newgame:
    sim_new(&g); led_off();
    for(;;){
        sim_add(&g);                                   /* next round */
        /* WATCH: play the sequence */
        draw(&fb0,h0,&fb1,h1,&ca,&cb,g.len,0,-1); if(pause_ignoring_keys(evfd,600)){ led_off(); return 0; }
        for(int i=0;i<g.len;i++){
            int pad=g.seq[i]; char s[16]; snprintf(s,sizeof s,"%d green",pad+1);
            led(s); draw(&fb0,h0,&fb1,h1,&ca,&cb,g.len,0,pad); if(pause_ignoring_keys(evfd,420)){ led_off(); return 0; }
            led_off(); draw(&fb0,h0,&fb1,h1,&ca,&cb,g.len,0,-1); if(pause_ignoring_keys(evfd,180)){ led_off(); return 0; }
        }
        /* YOUR TURN */
        draw(&fb0,h0,&fb1,h1,&ca,&cb,g.len,1,-1);
        int done=0;
        while(!done){
            int code=wait_key(evfd); if(code<0){ led_off(); return 0; }
            int pad=(code<1024)?codepad[code]:-1; if(pad<0) continue;
            char s[16]; snprintf(s,sizeof s,"%d green",pad+1); led(s);
            draw(&fb0,h0,&fb1,h1,&ca,&cb,g.len,1,pad); msleep(160); led_off();
            draw(&fb0,h0,&fb1,h1,&ca,&cb,g.len,1,-1);
            int r=sim_input(&g,pad);
            if(r==-1){                                 /* GAME OVER */
                if(g.len-1>best)best=g.len-1;
                led("1 red 2 red 3 red 4 red 5 red 6 red 7 red 8 red 9 red 10 red 11 red 12 red 13 red 14 red");
                draw(&fb0,h0,&fb1,h1,&ca,&cb,g.len-1,2,-1); if(pause_ignoring_keys(evfd,1500)){ led_off(); return 0; } led_off();
                int k=wait_key(evfd); if(k<0){ return 0; } goto newgame;
            }
            if(r==2){ draw(&fb0,h0,&fb1,h1,&ca,&cb,g.len,1,-1); msleep(350); done=1; }
        }
    }
}
#endif
