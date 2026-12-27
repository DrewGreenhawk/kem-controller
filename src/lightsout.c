/* Lights Out for the KEM. Board = the 14 side buttons (2 cols x 7 rows).
 * Each press flips its own light + up/down/across; start scrambled (all-red-ish),
 * win when all 14 are green. Always solvable (scrambled from a solved board).
 * Physical button LEDs are driven through Claude Code's tested `ledctl` tool;
 * the screen mirrors the board so it's playable/visible either way.
 * Button codes come in via argv[2] (KEYMAP_GAME order, buttons 1..14). */
#include "gfx.h"
#include "lightsout_core.h"
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <linux/input.h>
#define PW 320
#define PH 480
#define LEDCTL "/var/volatile/flash/kem/bin/ledctl"
#define Q_CODE 516          /* page/bottom-2 button quits */
#define NEW_CODE 517        /* page-1 button: new puzzle */
static int codecell[1024];  /* input code -> cell index 0..13 (-1 none) */
static uint16_t RED=0, GRN=0, DIM=0, EDGE=0, WHT=0;
#ifndef HOST_BUILD
static void set_leds(const LoBoard*b){
    char cmd[640]; int n=snprintf(cmd,sizeof cmd,"%s",LEDCTL);
    for(int i=0;i<LO_N;i++) n+=snprintf(cmd+n,sizeof cmd-n," %d %s",i+1,b->st[i]?"green":"red");
    if(n<(int)sizeof cmd){ int rc=system(cmd); (void)rc; }
}
#endif
/* screen s=0 shows col0 (cells 0..6, buttons 1..7); s=1 shows col1 (7..13, buttons 8..14) */
static void render(Canvas*c,int s,const LoBoard*b,int moves,int won){
    gfx_clear(c, rgb565(8,8,12));
    int gap=6, sh=(PH-gap*8)/7;                 /* 7 cells down the screen */
    for(int r=0;r<7;r++){
        int cell=s*7+r, y=gap+r*(sh+gap);
        uint16_t col = b->st[cell]?GRN:RED;
        gfx_fillrect(c,gap,y,PW-2*gap,sh,won?GRN:col);
        gfx_hline(c,gap,PW-gap,y,EDGE); gfx_hline(c,gap,PW-gap,y+sh,EDGE);
        gfx_vline(c,gap,y,y+sh,EDGE); gfx_vline(c,PW-gap,y,y+sh,EDGE);
        gfx_number(c,gap+10,y+sh/2-10,cell+1,3,WHT);
    }
    gfx_text(c,70,6,won?"SOLVED":"LIGHTS OUT",2,WHT);
    gfx_number(c,PW-54,6,moves,2,rgb565(150,150,170));
}
#ifndef HOST_BUILD
int main(int argc,char**argv){
    for(int i=0;i<1024;i++)codecell[i]=-1;
    if(argc>2){int i=0;const char*p=argv[2];while(*p&&i<LO_N){int kc=atoi(p);if(kc>=0&&kc<1024)codecell[kc]=i;i++;while(*p&&*p!=',')p++;if(*p==',')p++;}}
    RED=rgb565(210,40,40); GRN=rgb565(50,200,80); DIM=rgb565(30,30,40);
    EDGE=rgb565(70,70,92); WHT=rgb565(240,240,250);
    int evfd=open("/dev/input/event0",O_RDONLY|O_NONBLOCK);
    FB fb0,fb1; int h0=(fb_open(&fb0,"/dev/fb0")==0),h1=(fb_open(&fb1,"/dev/fb1")==0);
    Canvas ca=canvas_new(PW,PH),cb=canvas_new(PW,PH);
    srand((unsigned)time(0));
    LoBoard b; b.st[0]=0; lo_reset_green(&b); lo_scramble(&b,14);
    int moves=0, won=0;
#ifndef HOST_BUILD
    set_leds(&b);
#endif
    render(&ca,0,&b,moves,won); render(&cb,1,&b,moves,won);
    if(h0)fb_blit(&fb0,&ca); if(h1)fb_blit(&fb1,&cb);
    for(;;){
        struct input_event ev; int dirty=0;
        while(evfd>=0&&read(evfd,&ev,sizeof ev)==(int)sizeof ev){
            if(ev.type!=EV_KEY||ev.value!=1)continue;
            if(ev.code==Q_CODE){ return 0; }
            if(ev.code==NEW_CODE){ lo_scramble(&b,14); moves=0; won=0; dirty=1; continue; }
            int cell=(ev.code<1024)?codecell[ev.code]:-1;
            if(cell<0||won)continue;
            lo_press(&b,cell); moves++; dirty=1;
            if(lo_won(&b)) won=1;
        }
        if(dirty){
            set_leds(&b);
            render(&ca,0,&b,moves,won); render(&cb,1,&b,moves,won);
            if(h0)fb_blit(&fb0,&ca); if(h1)fb_blit(&fb1,&cb);
        }
        struct timespec ts={0,15000000L}; nanosleep(&ts,0);
    }
    return 0;
}
#endif
