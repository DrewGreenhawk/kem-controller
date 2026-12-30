/* Matrix rain screensaver -- green code falls from the top screen (fb0) into the
 * bottom (fb1); the side buttons flicker green as a stream passes their row.
 * Any button exits. Build: arm-linux-gnueabi-gcc -O2 -march=armv5te -static -fcommon -w
 *   src/matrix.c -lm -o bin/matrix.arm   (preview: gcc -DHOST_BUILD) */
#include "gfx.h"
#include "saver.h"
#include <stdlib.h>
#define PW 320
#define PH 480
#define WORLDH 960
#define COLW 16
#define NCOL (PW/COLW)       /* 20 columns */
#define COLH 18
#define TRAIL 22
static const char GLYPH[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
typedef struct { float y, speed; int len; char ch[TRAIL]; } Col;
static Col col[NCOL];
static int seeded=0;

static void respawn(Col*c){
    c->y = -(float)(rand()%400);
    c->speed = 90.0f + rand()%150;
    c->len = 8 + rand()%(TRAIL-8);
    for(int k=0;k<TRAIL;k++) c->ch[k]=GLYPH[rand()%(sizeof GLYPH-1)];
}
static void ss_init(void){ for(int i=0;i<NCOL;i++){ respawn(&col[i]); col[i].y=(float)(rand()%(WORLDH+200)-100); } seeded=1; }
static void update(float dt){
    if(!seeded) ss_init();
    for(int i=0;i<NCOL;i++){
        col[i].y += col[i].speed*dt;
        if(col[i].y - col[i].len*COLH > WORLDH) respawn(&col[i]);
        if(rand()%6==0) col[i].ch[rand()%TRAIL]=GLYPH[rand()%(sizeof GLYPH-1)];
    }
}
static void render(Canvas*c,int screen){
    gfx_clear(c,rgb565(0,4,0));
    float yoff=screen*PH;
    for(int i=0;i<NCOL;i++){
        int x=i*COLW+2;
        for(int k=0;k<col[i].len;k++){
            float gy=col[i].y-k*COLH; int sy=(int)(gy-yoff);
            if(sy<=-COLH||sy>=PH) continue;
            char s[2]={col[i].ch[k],0}; uint16_t co;
            if(k==0) co=rgb565(190,255,200);                 /* bright head */
            else { int g=60+(col[i].len-k)*190/col[i].len; if(g>255)g=255; co=rgb565(0,g,25); }
            gfx_text(c,x,sy,s,2,co);
        }
    }
}
static void leds(unsigned char*st){
    for(int b=0;b<14;b++){
        float wy = (b<7)? (b+0.5f)*PH/7.0f : PH+(b-7+0.5f)*PH/7.0f;
        for(int i=0;i<NCOL;i++) if(col[i].y>wy-COLH*1.6f && col[i].y<wy+COLH*1.6f){ st[b]=1; break; }
    }
}
#ifdef HOST_BUILD
#include <stdio.h>
int main(int argc,char**argv){
    srand(7); ss_init();
    Canvas t=canvas_new(PW,PH),b=canvas_new(PW,PH);
    int N=argc>1?atoi(argv[1]):60;
    for(int f=0;f<N;f++){ update(0.05f);
        render(&t,0);render(&b,1);
        char fn[64]; snprintf(fn,sizeof fn,"/tmp/matrix_t_%03d.raw",f); gfx_save_raw(&t,fn);
        snprintf(fn,sizeof fn,"/tmp/matrix_b_%03d.raw",f); gfx_save_raw(&b,fn); }
    printf("matrix: %d frames\n",N); return 0;
}
#else
int main(void){ srand((unsigned)saver_now_ms()); ss_init(); return saver_run(update,render,leds); }
#endif
