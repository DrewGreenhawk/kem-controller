/* Lava lamp screensaver (v2) -- metaball flow like a real lamp: a hot pool at the
 * base, blobs that rise, neck, merge and pinch off, drifting between fb0 (top) and
 * fb1 (bottom). Purple lava on blue liquid, green base glow. Buttons glow green as
 * a blob passes. Any button exits.
 * Field uses only mul/add (no per-pixel divide -- ARMv5 has none) at half-res, then
 * 2x2 blocks to the panel. Build: arm-linux-gnueabi-gcc -O2 -march=armv5te -static
 *   -fcommon -w src/lavalamp.c -lm -o bin/lavalamp.arm  (preview: gcc -DHOST_BUILD) */
#include "gfx.h"
#include "saver.h"
#include <stdlib.h>
#include <math.h>
#define PW 320
#define PH 480
#define HW 160          /* half-res field width  */
#define HH 240          /* half-res field height per screen */
#define NB 7
static uint16_t BG,GLOW,EDGE,MIDC,CORE;
typedef struct { float x0,ax,wx,px; float y0,ay,wy,py; float r,invr2; } Blob;
static Blob blob[NB];
static float g_t=0; static int seeded=0;
static float bx(int i){ return blob[i].x0 + blob[i].ax*sinf(g_t*blob[i].wx+blob[i].px); }
static float by(int i){ return blob[i].y0 + blob[i].ay*sinf(g_t*blob[i].wy+blob[i].py); }

static void seed(void){
    /* two anchored base blobs (the hot pool) */
    blob[0]=(Blob){130,16,0.12f,0, 898,10,0.16f,0, 96,0};
    blob[1]=(Blob){186,14,0.15f,2, 906,9, 0.13f,1, 82,0};
    /* risers: slow vertical travel from base (~880) up to the top (~130) */
    float X[5]={92,152,214,120,196}, R[5]={56,44,60,40,50};
    float WY[5]={0.10f,0.135f,0.17f,0.12f,0.155f}, PH_[5]={0.3f,1.9f,3.4f,5.0f,2.6f};
    for(int i=0;i<5;i++) blob[2+i]=(Blob){X[i],22,0.07f+0.01f*i,PH_[i], 505,375,WY[i],PH_[i], R[i],0};
    seeded=1;
}
static void update(float dt){ if(!seeded)seed(); g_t+=dt;
    for(int i=0;i<NB;i++){ float r=blob[i].r; blob[i].invr2=1.0f/(r*r); }
}
static uint16_t shade(float f){
    if(f<0.42f) return BG;
    if(f<0.80f) return EDGE;
    if(f<1.55f) return MIDC;
    return CORE;
}
static void render(Canvas*c,int screen){
    gfx_clear(c,BG);
    /* warm green base glow behind the liquid (drawn first, blobs go over it) */
    if(screen==1) for(int y=380;y<PH;y++){ int a=(y-380)*110/(PH-380);
        gfx_hline(c,0,PW,y,rgb565(14,30+a,66+a/3)); }
    float px[NB],py[NB],ir[NB];
    for(int i=0;i<NB;i++){ px[i]=bx(i); py[i]=by(i); ir[i]=blob[i].invr2; }
    float yoff=screen*PH;
    for(int sy=0;sy<HH;sy++){
        float wy=sy*2+yoff;
        for(int sx=0;sx<HW;sx++){
            float fx=sx*2, f=0;
            for(int i=0;i<NB;i++){ float dx=fx-px[i],dy=wy-py[i],t=1.0f-(dx*dx+dy*dy)*ir[i]; if(t>0)f+=t*t; }
            if(f>=0.42f) gfx_fillrect(c,sx*2,sy*2,2,2,shade(f));
        }
    }
}
static void leds(unsigned char*st){
    for(int b=0;b<14;b++){ float wy=(b<7)?(b+0.5f)*PH/7.0f:PH+(b-7+0.5f)*PH/7.0f;
        for(int i=0;i<NB;i++){ float d=by(i)-wy; if(d<0)d=-d; if(d<blob[i].r){ st[b]=1; break; } } }
}
static void set_colors(void){
    BG=rgb565(16,18,70); GLOW=rgb565(20,120,70);
    EDGE=rgb565(150,25,165); MIDC=rgb565(195,70,215); CORE=rgb565(235,140,245);
}
#ifdef HOST_BUILD
#include <stdio.h>
int main(void){
    set_colors(); seed();
    Canvas t=canvas_new(PW,PH),b=canvas_new(PW,PH);
    for(int f=0;f<110;f++){ update(0.13f);
        render(&t,0);render(&b,1);
        char fn[64]; snprintf(fn,sizeof fn,"/tmp/lava_t_%03d.raw",f); gfx_save_raw(&t,fn);
        snprintf(fn,sizeof fn,"/tmp/lava_b_%03d.raw",f); gfx_save_raw(&b,fn); }
    printf("lava v2 done\n"); return 0;
}
#else
int main(void){ set_colors(); seed(); return saver_run(update,render,leds); }
#endif
