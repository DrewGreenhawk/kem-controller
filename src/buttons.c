/* buttons - home screen. Two 320x480 panels showing the same menu, one row per
 * side button. Buttons 1-7 are beside the first screen, 8-14 beside the second.
 *   Row 1 (button 1 or 8)  -> Lights Out   (rc 44)
 *   Row 2 (button 2 or 9)  -> Simon        (rc 45)
 *   Row 3 (button 3 or 10) -> Sidecar Hero (rc 42)
 *   Row 4 (button 4 or 11) -> Doom         (rc 43)
 *   Row 5 (button 5 or 12) -> Ms. Pac-Man  (rc 46, NES)
 *   Row 6 (button 6 or 13) -> Super Mario  (rc 47, NES)
 *   Row 7 is free and just lights up when pressed. Page 1/2 do nothing here.
 * argv[2] = KEYMAP_ALL: input codes for buttons 1-14, then page 1, page 2.
 * Build: zig cc -target arm-linux-musleabi -mcpu=arm926ej_s -Os -std=gnu99 -static -s
 *        -o bin/menu.arm src/buttons.c -lm
 * Preview on a PC: gcc -DHOST_BUILD, writes menu.raw (320x480 RGB565).
 */
#include "gfx.h"
#include <time.h>
#define PW 320
#define PH 480
#define KMAX 1024
#define ROWS 7

/* Exit code for a button index (0-13 side, 14 page 1, 15 page 2), 0 = none. */
static int action(int idx){
    static const int rc[ROWS]={44,45,42,43,46,47,0};
    return idx>=0&&idx<14?rc[idx%ROWS]:0;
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
    row(c,0,rgb565(100,70,10),rgb565(245,185,60),"LIGHTS OUT");
    row(c,1,rgb565(75,25,100),rgb565(190,110,240),"SIMON");
    row(c,2,rgb565(18,42,100),rgb565(90,140,250),"SIDECAR HERO");
    row(c,3,rgb565(20,80,36),rgb565(80,210,110),"DOOM");
    row(c,4,rgb565(115,30,75),rgb565(255,130,190),"MS PAC-MAN");
    row(c,5,rgb565(120,20,15),rgb565(250,90,70),"SUPER MARIO");
    for(int r=6;r<ROWS;r++)
        row(c,r,held[s*ROWS+r]>0?rgb565(235,60,60):rgb565(18,18,25),rgb565(45,45,60),"");
}
#ifdef HOST_BUILD
int main(void){
    int held[16]={0};held[6]=1;
    Canvas c=canvas_new(PW,PH);render(&c,0,held);gfx_save_raw(&c,"menu.raw");
    static const int want[16]={44,45,42,43,46,47,0,44,45,42,43,46,47,0,0,0};
    for(int i=0;i<16;i++)if(action(i)!=want[i]){printf("action(%d) FAIL\n",i);return 1;}
    printf("actions ok\n");return 0;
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
            int rc=action(idx); if(rc)return rc;
            held[idx]=8;
        }
        for(int i=0;i<16;i++)if(held[i]>0)held[i]--;
        render(&ca,0,held);render(&cb,1,held);
        if(h0)fb_blit(&fb0,&ca);if(h1)fb_blit(&fb1,&cb);
        struct timespec ts={0,33000000L};nanosleep(&ts,0);
    }
}
#endif
