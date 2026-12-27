/* buttons - the "home" screen / macropad visualizer.
 * Portrait (normal orientation): a stack of N key slots, one per physical key.
 * Press a key -> its bar lights up (the press notification).
 * The designated SWARM key exits with code 42 so the launcher starts the game.
 *
 * Device: reads /dev/input/event0, draws /dev/fb0 (upright, no rotation).
 * Test:   BTN_FRAMES=N BTN_SCRIPT=file BTN_OUT=dir  -> scripted + frame dump.
 */
#include "gfx.h"
#include <time.h>
#ifndef HOST_BUILD
#include <fcntl.h>
#include <unistd.h>
#include <linux/input.h>
#endif

#define W 320
#define H 960

static uint16_t C_BG, C_SLOT, C_EDGE, C_LIT, C_TXT, C_SWARM;

#ifndef HOST_BUILD
static int ev_fd=-1; static int keymap[256];
static void input_open(int n,const char*mapcsv){
    ev_fd=open("/dev/input/event0",O_RDONLY|O_NONBLOCK);
    for(int i=0;i<256;i++) keymap[i]=-1;
    if(mapcsv){int col=0;const char*p=mapcsv;
        while(*p&&col<n){int kc=atoi(p);if(kc>=0&&kc<256)keymap[kc]=col;col++;
            while(*p&&*p!=',')p++;if(*p==',')p++;}
    } else for(int c=0;c<n;c++){int kc=2+c;if(kc<256)keymap[kc]=c;}
}
static void input_poll(int*down,int n){
    if(ev_fd<0)return; struct input_event ev;
    while(read(ev_fd,&ev,sizeof ev)==sizeof ev){
        if(ev.type==EV_KEY && ev.code<256){int c=keymap[ev.code];
            if(c>=0&&c<n){ if(ev.value==1)down[c]=1; else if(ev.value==0)down[c]=0; }}
    }
}
#else
typedef struct{int f,c,v;}Scr; static Scr scr[4096]; static int scrn=0;
static void input_open(int n,const char*m){(void)n;(void)m;
    const char*f=getenv("BTN_SCRIPT");if(!f)return;FILE*fp=fopen(f,"r");if(!fp)return;
    int a,b,v; while(fscanf(fp,"%d %d %d",&a,&b,&v)==3&&scrn<4096){scr[scrn].f=a;scr[scrn].c=b;scr[scrn].v=v;scrn++;}
    fclose(fp);}
static int g_frame=0;
static void input_poll(int*down,int n){
    for(int i=0;i<scrn;i++) if(scr[i].f==g_frame&&scr[i].c<n) down[scr[i].c]=scr[i].v;
}
#endif

int main(int argc,char**argv){
    int n = argc>1?atoi(argv[1]):14; if(n<1)n=1; if(n>20)n=20;
    const char*mapcsv=argc>2?argv[2]:0;
    int swarm_key = argc>3?atoi(argv[3]):(n-1);   /* which slot launches Swarm */

    C_BG=rgb565(10,10,14); C_SLOT=rgb565(26,26,34); C_EDGE=rgb565(60,60,75);
    C_LIT=rgb565(235,60,60); C_TXT=rgb565(210,210,220); C_SWARM=rgb565(60,120,235);

    Canvas cv=canvas_new(W,H);
    int *down=calloc(n,sizeof(int));
    int *held=calloc(n,sizeof(int));   /* linger a few frames so a tap is visible */
    input_open(n,mapcsv);

    int headless=getenv("BTN_FRAMES")!=0;
    int maxf=headless?atoi(getenv("BTN_FRAMES")):-1;
    const char*outdir=getenv("BTN_OUT");
#ifndef HOST_BUILD
    FB fb; int have=(fb_open(&fb)==0);
#endif
    int gap=6, slot_h=(H-gap*(n+1))/n;

    for(int frame=0;;frame++){
#ifdef HOST_BUILD
        g_frame=frame;
#endif
        if(maxf>=0&&frame>=maxf) break;
        input_poll(down,n);
        for(int c=0;c<n;c++){ if(down[c]) held[c]=5; else if(held[c]>0) held[c]--; }

        /* SWARM launch */
        if(down[swarm_key]){ printf("launch swarm\n"); free(down);free(held); return 42; }

        gfx_clear(&cv,C_BG);
        for(int c=0;c<n;c++){
            int y=gap+c*(slot_h+gap);
            int lit = held[c]>0;
            uint16_t base = (c==swarm_key)?C_SWARM:C_SLOT;
            gfx_fillrect(&cv,gap,y,W-2*gap,slot_h, lit?C_LIT:base);
            /* edge */
            gfx_hline(&cv,gap,W-gap,y,C_EDGE); gfx_hline(&cv,gap,W-gap,y+slot_h,C_EDGE);
            gfx_vline(&cv,gap,y,y+slot_h,C_EDGE); gfx_vline(&cv,W-gap,y,y+slot_h,C_EDGE);
            /* key number */
            gfx_number(&cv,gap+14,y+slot_h/2-10,c+1,3,C_TXT);
            /* press bar: a solid block on the right when lit */
            if(lit) gfx_fillrect(&cv,W-gap-40,y+8,28,slot_h-16,rgb565(255,255,255));
        }
        if(outdir){char p[256];snprintf(p,sizeof p,"%s/b%04d.raw",outdir,frame);gfx_save_raw(&cv,p);}
#ifndef HOST_BUILD
        else if(have) fb_blit(&fb,&cv);
        if(!headless){struct timespec ts={0,33000000L};nanosleep(&ts,0);}
#endif
    }
    printf("buttons end\n"); return 0;
}
