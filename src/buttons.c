/* buttons - home screen. The two 320x480 panels form ONE continuous menu of up
 * to 14 slots (no longer mirrored): buttons 1-7 are slots 1-7 on the first
 * screen, buttons 8-14 are slots 8-14 on the second. Each button launches its
 * own game, so there's room to keep adding titles.
 *   1 Lights Out (44)   2 Simon (45)        3 Sidecar Hero (42)
 *   4 Doom (43)         5 Ms. Pac-Man (46)  6 Super Mario (47)
 *   7 Tetris (48)       8 Mario Bros (49)   9 Frogger (50)
 *   10-12 free (light up, no action yet)
 *   13 Hourglass (51)   14 Screensavers: opens a second page, handled in here:
 *      1 Matrix (52)    2 Lava Lamp (53)    3 Bat Colony (54)
 *      14 or Page 2 = back to the main menu
 * Ms. Pac-Man/Super Mario/Tetris/Mario Bros are NES ROMs via nes_kem.arm.
 * argv[2] = KEYMAP_ALL: input codes for buttons 1-14, then page 1, page 2.
 * Build: zig cc -target arm-linux-musleabi -mcpu=arm926ej_s -Os -std=gnu99 -static -s
 *        -o bin/menu.arm src/buttons.c -lm
 *   (or arm-linux-gnueabi-gcc -O2 -march=armv5te -static -fcommon, like the others)
 * Preview on a PC: gcc -DHOST_BUILD, writes menu0-3.raw (320x480 RGB565).
 */
#include "gfx.h"
#include <time.h>
#define PW 320
#define PH 480
#define KMAX 1024
#define ROWS 7              /* slots per screen; 2 screens = 14 slots */

/* fill + edge stored as RGB components (rgb565() isn't a constant initializer) */
typedef struct { int rc; const char*name; unsigned char fr,fg,fb, er,eg,eb; } MenuItem;
#define GO_MAIN   -1        /* rc < 0 switches page instead of exiting */
#define GO_SAVERS -2
/* 14 slots per page, one per side button. rc 0 = empty slot (no game yet). */
static const MenuItem items[2][14]={{
    {44,"LIGHTS OUT",  100,70,10, 245,185,60},
    {45,"SIMON",       75,25,100, 190,110,240},
    {42,"SIDECAR HERO",18,42,100, 90,140,250},
    {43,"DOOM",        20,80,36,  80,210,110},
    {46,"MS PAC-MAN",  115,30,75, 255,130,190},
    {47,"SUPER MARIO", 120,20,15, 250,90,70},
    {48,"TETRIS",      20,60,110, 80,170,255},
    {49,"MARIO BROS",  110,55,10, 250,160,60},
    {50,"FROGGER",     60,90,10,  170,230,60},
    {0,"",0,0,0,0,0,0},{0,"",0,0,0,0,0,0},{0,"",0,0,0,0,0,0},
    {51,"HOURGLASS",   95,70,25,  228,186,92},
    {GO_SAVERS,"SCREENSAVERS", 15,75,80, 80,215,220},
},{
    {52,"MATRIX",      5,60,20,   60,230,100},
    {53,"LAVA LAMP",   95,25,100, 215,110,235},
    {54,"BAT COLONY",  90,15,20,  230,70,70},
    {0,"",0,0,0,0,0,0},{0,"",0,0,0,0,0,0},{0,"",0,0,0,0,0,0},{0,"",0,0,0,0,0,0},
    {0,"",0,0,0,0,0,0},{0,"",0,0,0,0,0,0},{0,"",0,0,0,0,0,0},{0,"",0,0,0,0,0,0},{0,"",0,0,0,0,0,0},{0,"",0,0,0,0,0,0},
    {GO_MAIN,"BACK",   50,50,60,  170,170,190},
}};
static int page=0;          /* 0 = main menu, 1 = screensavers */
/* Exit code (or GO_*) for a button index (0-13 side, 14 page 1, 15 page 2), 0 = none. */
static int action(int idx){
    if(idx==15&&page) return GO_MAIN;
    return (idx>=0&&idx<14)?items[page][idx].rc:0;
}

static void row(Canvas*c,int r,uint16_t fill,uint16_t edge,const char*name){
    int y=6+r*68,h=62;                /* same row spacing as the games */
    gfx_fillrect(c,8,y,PW-16,h,fill);
    gfx_hline(c,8,PW-8,y,edge);gfx_hline(c,8,PW-8,y+h,edge);
    gfx_vline(c,8,y,y+h,edge);gfx_vline(c,PW-8,y,y+h,edge);
    gfx_text(c,22,y+(h-21)/2,name,3,rgb565(240,240,250));
}
static void render(Canvas*c,int s,const int*held){
    gfx_clear(c,rgb565(8,8,12));
    for(int r=0;r<ROWS;r++){
        int slot=s*ROWS+r; const MenuItem*m=&items[page][slot];
        if(m->rc) row(c,r,rgb565(m->fr,m->fg,m->fb),rgb565(m->er,m->eg,m->eb),m->name); /* in use */
        else      row(c,r, held[slot]>0?rgb565(235,60,60):rgb565(18,18,25),
                           rgb565(45,45,60), "");             /* free slot */
    }
}
#ifdef HOST_BUILD
int main(void){
    int held[16]={0};held[9]=1;   /* pretend button 10 (first free slot) is held */
    Canvas c=canvas_new(PW,PH);
    render(&c,0,held);gfx_save_raw(&c,"menu0.raw");
    render(&c,1,held);gfx_save_raw(&c,"menu1.raw");
    held[9]=0;page=1;
    render(&c,0,held);gfx_save_raw(&c,"menu2.raw");
    render(&c,1,held);gfx_save_raw(&c,"menu3.raw");
    static const int want[2][16]={{44,45,42,43,46,47,48,49,50,0,0,0,51,GO_SAVERS,0,0},
                                  {52,53,54,0,0,0,0,0,0,0,0,0,0,GO_MAIN,0,GO_MAIN}};
    for(page=0;page<2;page++)for(int i=0;i<16;i++)if(action(i)!=want[page][i]){
        printf("page %d action(%d) FAIL got %d want %d\n",page,i,action(i),want[page][i]);return 1;}
    printf("actions ok (both pages)\n");return 0;
}
#else
#include <fcntl.h>
#include <unistd.h>
#include <linux/input.h>
/* The KEM's 32-bit kernel sends 16-byte events; a 64-bit time_t libc could differ. */
_Static_assert(sizeof(struct input_event)==16,"input_event must match the KEM kernel");
static int keymap[KMAX];
int main(int argc,char**argv){
    for(int i=0;i<KMAX;i++)keymap[i]=-1;
    if(argc>2){int idx=0;const char*p=argv[2];while(*p&&idx<16){int kc=atoi(p);
        if(kc>=0&&kc<KMAX)keymap[kc]=idx;idx++;while(*p&&*p!=',')p++;if(*p==',')p++;}}
    int evfd=open("/dev/input/event0",O_RDONLY|O_NONBLOCK);
    FB fb0,fb1; int h0=(fb_open(&fb0,"/dev/fb0")==0),h1=(fb_open(&fb1,"/dev/fb1")==0);
    /* static, not malloc: Zig's ARMv5 malloc doesn't link (needs atomics) */
    static uint16_t pa[PW*PH],pb[PW*PH];
    Canvas ca={PW,PH,pa},cb={PW,PH,pb};
    int held[16]={0};
    for(;;){
        struct input_event ev;
        while(evfd>=0&&read(evfd,&ev,sizeof ev)==(int)sizeof ev){
            if(ev.type!=EV_KEY||ev.code>=KMAX||ev.value!=1)continue;
            int idx=keymap[ev.code]; if(idx<0)continue;
            int rc=action(idx); if(rc>0)return rc;
            if(rc<0){ page=(rc==GO_SAVERS); memset(held,0,sizeof held); continue; }
            held[idx]=8;
        }
        for(int i=0;i<16;i++)if(held[i]>0)held[i]--;
        render(&ca,0,held);render(&cb,1,held);
        if(h0)fb_blit(&fb0,&ca);if(h1)fb_blit(&fb1,&cb);
        struct timespec ts={0,33000000L};nanosleep(&ts,0);
    }
}
#endif
