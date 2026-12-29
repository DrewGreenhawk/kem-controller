/* Lights Out for the KEM. Board = the 14 side buttons (2 cols x 7 rows).
 * Each press flips its own light + up/down/across; start scrambled (all-red-ish),
 * win when all 14 are green. Always solvable (scrambled from a solved board).
 * Physical button LEDs are driven through Claude Code's tested `ledctl` tool;
 * the screen mirrors the board so it's playable/visible either way.
 * On a win every button flashes green for 3 s, then the 14 stay green.
 * Build: zig cc -target arm-linux-musleabi -mcpu=arm926ej_s -Os -std=gnu99 -static -s
 *        -o bin/lightsout.arm src/lightsout.c -lm
 * (add -DSCRAMBLE=1 for a test build that is one press from solved)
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
#ifndef SCRAMBLE
#define SCRAMBLE 14         /* easy-mode scramble presses */
#endif
#define SCRAMBLE_HARD 22    /* hard mode mixes more (3 colors) */
#define LO_MOVES(b) ((b).ncol==3?SCRAMBLE_HARD:SCRAMBLE)
#define FLASH_MS 250        /* win flash: this long off, then this long green */
#define FLASH_STEPS 12      /* off/green steps, ending on green */
static int codecell[1024];  /* input code -> cell index 0..13 (-1 none) */
static uint16_t RED=0, GRN=0, AMB=0, DIM=0, EDGE=0, WHT=0, LBL=0;
/* cell value -> color: top value = green (solved), 0 = red, middle = amber */
static uint16_t cell_color(const LoBoard*b,int v){
    if(v==b->ncol-1) return GRN;
    if(v==0)         return RED;
    return AMB;
}
#ifndef HOST_BUILD
static const char*led_name(const LoBoard*b,int v){
    if(v==b->ncol-1) return "green";
    if(v==0)         return "red";
    return "amber";
}
static void set_leds(const LoBoard*b){
    char cmd[640]; int n=snprintf(cmd,sizeof cmd,"%s",LEDCTL);
    for(int i=0;i<LO_N;i++) n+=snprintf(cmd+n,sizeof cmd-n," %d %s",i+1,led_name(b,b->st[i]));
    if(n<(int)sizeof cmd){ int rc=system(cmd); (void)rc; }
}
#endif
#ifndef HOST_BUILD
/* The KEM's 32-bit kernel sends 16-byte events; a 64-bit time_t libc could differ. */
_Static_assert(sizeof(struct input_event)==16,"input_event must match the KEM kernel");
static void flash_leds(int on){
    char cmd[640]; int n=snprintf(cmd,sizeof cmd,"%s",LEDCTL);
    if(!on) n+=snprintf(cmd+n,sizeof cmd-n," off");
    else{
        for(int i=0;i<LO_N;i++) n+=snprintf(cmd+n,sizeof cmd-n," %d green",i+1);
        n+=snprintf(cmd+n,sizeof cmd-n," page1 green page2 green");
    }
    if(n<(int)sizeof cmd){ int rc=system(cmd); (void)rc; }
}
static long now_ms(void){ struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return (long)t.tv_sec*1000+t.tv_nsec/1000000; }
#endif
/* screen s=0 shows col0 (cells 0..6, buttons 1..7); s=1 shows col1 (7..13, buttons 8..14) */
static void render(Canvas*c,int s,const LoBoard*b,int moves,int won){
    gfx_clear(c, rgb565(8,8,12));
    int gap=6, sh=(PH-gap*8)/7;                 /* 7 cells down the screen */
    for(int r=0;r<7;r++){
        int cell=s*7+r, y=gap+r*(sh+gap);
        uint16_t col = won?GRN:cell_color(b,b->st[cell]);
        gfx_fillrect(c,gap,y,PW-2*gap,sh,col);
        gfx_hline(c,gap,PW-gap,y,EDGE); gfx_hline(c,gap,PW-gap,y+sh,EDGE);
        gfx_vline(c,gap,y,y+sh,EDGE); gfx_vline(c,PW-gap,y,y+sh,EDGE);
        gfx_number(c,gap+10,y+sh/2-10,cell+1,3,WHT);
    }
    gfx_text(c,70,6,won?"SOLVED":"LIGHTS OUT",2,WHT);
    gfx_number(c,PW-54,6,moves,2,rgb565(150,150,170));
    /* tiny mode label + hint, tucked along the very bottom edge */
    gfx_text(c,6,PH-9,b->ncol==3?"HARD":"EASY",1,b->ncol==3?AMB:GRN);
    gfx_text(c,44,PH-9,"1=MODE",1,LBL);
}
#ifndef HOST_BUILD
int main(int argc,char**argv){
    for(int i=0;i<1024;i++)codecell[i]=-1;
    if(argc>2){int i=0;const char*p=argv[2];while(*p&&i<LO_N){int kc=atoi(p);if(kc>=0&&kc<1024)codecell[kc]=i;i++;while(*p&&*p!=',')p++;if(*p==',')p++;}}
    RED=rgb565(210,40,40); GRN=rgb565(50,200,80); AMB=rgb565(235,160,30); DIM=rgb565(30,30,40);
    EDGE=rgb565(70,70,92); WHT=rgb565(240,240,250); LBL=rgb565(130,130,150);
    int evfd=open("/dev/input/event0",O_RDONLY|O_NONBLOCK);
    FB fb0,fb1; int h0=(fb_open(&fb0,"/dev/fb0")==0),h1=(fb_open(&fb1,"/dev/fb1")==0);
    /* static, not malloc: Zig's ARMv5 malloc doesn't link (needs atomics) */
    static uint16_t pa[PW*PH],pb[PW*PH];
    Canvas ca={PW,PH,pa},cb={PW,PH,pb};
    srand((unsigned)time(0));
    LoBoard b; lo_reset(&b,2); lo_scramble(&b,LO_MOVES(b));   /* start in easy mode */
    int moves=0, won=0, step=-1; long next=0;   /* step: win flash, -1 = idle */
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
            if(ev.code==NEW_CODE){ b.ncol=(b.ncol==2)?3:2; lo_scramble(&b,LO_MOVES(b)); moves=0; won=0; step=-1; dirty=1; continue; }  /* toggle easy/hard + fresh puzzle */
            int cell=(ev.code<1024)?codecell[ev.code]:-1;
            if(cell<0||won)continue;
            lo_press(&b,cell); moves++; dirty=1;
            if(lo_won(&b)){ won=1; step=0; next=now_ms(); }
        }
        if(dirty){
            if(step<0) set_leds(&b);
            render(&ca,0,&b,moves,won); render(&cb,1,&b,moves,won);
            if(h0)fb_blit(&fb0,&ca); if(h1)fb_blit(&fb1,&cb);
        }
        if(step>=0&&now_ms()>=next){          /* keys still work while flashing */
            if(step<FLASH_STEPS){ flash_leds(step&1); step++; next=now_ms()+FLASH_MS; }
            else{ set_leds(&b); step=-1; }
        }
        struct timespec ts={0,15000000L}; nanosleep(&ts,0);
    }
    return 0;
}
#endif
