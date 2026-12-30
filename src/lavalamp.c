/* Lava lamp screensaver -- big slow red/orange blobs drift up and down across
 * both screens (fb0 top, fb1 bottom). Side buttons glow red as a blob passes.
 * Any button exits. Build: arm-linux-gnueabi-gcc -O2 -march=armv5te -static -fcommon -w
 *   src/lavalamp.c -lm -o bin/lavalamp.arm   (preview: gcc -DHOST_BUILD) */
#include "gfx.h"
#include "saver.h"
#include <stdlib.h>
#include <math.h>
#define PW 320
#define PH 480
#define WORLDH 960
#define NBLOB 6
static uint16_t BG;
typedef struct { float x, base, amp, w, phase, r, rp; } Blob;
static Blob blob[NBLOB];
static float g_t=0;
static int seeded=0;

static void seed(void){
    for(int i=0;i<NBLOB;i++){
        blob[i].x    = 50 + rand()%220;
        blob[i].base = 120 + rand()%720;
        blob[i].amp  = 200 + rand()%260;
        blob[i].w    = 0.12f + (rand()%100)/900.0f;   /* slow */
        blob[i].phase= (rand()%628)/100.0f;
        blob[i].r    = 48 + rand()%46;
        blob[i].rp   = 0.25f + (rand()%100)/300.0f;
    }
    seeded=1;
}
static float blob_y(int i){ return blob[i].base + blob[i].amp*sinf(g_t*blob[i].w+blob[i].phase); }
static float blob_r(int i){ return blob[i].r*(1.0f+0.18f*sinf(g_t*blob[i].rp*1.7f+blob[i].phase)); }
static void update(float dt){ if(!seeded)seed(); g_t+=dt; }

/* soft blob: concentric discs from dark-red rim to hot core (overlaps blend by overdraw) */
static void disc(Canvas*c,int cx,int cy,int r,uint16_t col){
    for(int dy=-r;dy<=r;dy++){ int yy=cy+dy; if(yy<0||yy>=PH)continue;
        int xw=(int)sqrtf((float)(r*r-dy*dy)); gfx_hline(c,cx-xw,cx+xw,yy,col); }
}
static void render(Canvas*c,int screen){
    gfx_clear(c,BG);
    float yoff=screen*PH;
    for(int i=0;i<NBLOB;i++){
        int cx=(int)blob[i].x, cy=(int)(blob_y(i)-yoff), r=(int)blob_r(i);
        if(cy< -r-4 || cy> PH+r+4) continue;
        disc(c,cx,cy,r,      rgb565(120,14,0));
        disc(c,cx,cy,r*3/4,  rgb565(200,45,0));
        disc(c,cx,cy,r/2,    rgb565(240,110,20));
        disc(c,cx,cy,r/4,    rgb565(255,170,70));
    }
}
static void leds(unsigned char*st){
    for(int b=0;b<14;b++){
        float wy=(b<7)?(b+0.5f)*PH/7.0f:PH+(b-7+0.5f)*PH/7.0f;
        for(int i=0;i<NBLOB;i++){ float d=blob_y(i)-wy; if(d<0)d=-d; if(d<blob_r(i)){ st[b]=2; break; } }
    }
}
#ifdef HOST_BUILD
#include <stdio.h>
int main(void){
    BG=rgb565(22,4,8); srand(5); seed();
    Canvas t=canvas_new(PW,PH),b=canvas_new(PW,PH);
    for(int f=0;f<80;f++){ update(0.22f);         /* fast-forward so drift shows in preview */
        render(&t,0);render(&b,1);
        char fn[64]; snprintf(fn,sizeof fn,"/tmp/lava_t_%03d.raw",f); gfx_save_raw(&t,fn);
        snprintf(fn,sizeof fn,"/tmp/lava_b_%03d.raw",f); gfx_save_raw(&b,fn); }
    printf("lava done\n"); return 0;
}
#else
int main(void){ BG=rgb565(22,4,8); srand((unsigned)saver_now_ms()); seed(); return saver_run(update,render,leds); }
#endif
