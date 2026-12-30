/* Lava lamp screensaver (v2) -- metaball flow like a real lamp: a hot pool at the
 * base, blobs that rise, neck, merge and pinch off, drifting between fb0 (top) and
 * fb1 (bottom). Lava fades red -> green -> blue -> red, FADE_S seconds per
 * change, on blue liquid with a green base glow. Button lights stay off. Any button
 * exits.
 * Speed: the KEM has no FPU, so floats are used only for the 7 blob positions. The
 * field is integer, each blob touches only the pixels inside it, only pixels whose
 * colour changed are written, and child processes do the slow panel refresh.
 * SAVER_FPS=1 prints the frame rate. Build: arm-linux-gnueabi-gcc -O2 -march=armv5te -static
 *   -fcommon -w src/lavalamp.c kem_led/kem_led.c -lm -o bin/lavalamp.arm  (preview: gcc -DHOST_BUILD) */
#include "gfx.h"
#include "saver.h"
#include <stdlib.h>
#include <math.h>
#define PW 320
#define PH 480
#define NB 7
typedef struct { float x0,ax,wx,px; float y0,ay,wy,py; int r; } Blob;
static Blob blob[NB];
static float g_t=0; static int seeded=0;
static float bx(int i){ return blob[i].x0 + blob[i].ax*sinf(g_t*blob[i].wx+blob[i].px); }
static float by(int i){ return blob[i].y0 + blob[i].ay*sinf(g_t*blob[i].wy+blob[i].py); }

static void seed(void){
    /* two anchored base blobs (the hot pool) */
    blob[0]=(Blob){130,16,0.12f,0, 898,10,0.16f,0, 96};
    blob[1]=(Blob){186,14,0.15f,2, 906,9, 0.13f,1, 82};
    /* risers: slow vertical travel from base (~880) up to the top (~130) */
    float X[5]={92,152,214,120,196}, R[5]={56,44,60,40,50};
    float WY[5]={0.10f,0.135f,0.17f,0.12f,0.155f}, PH_[5]={0.3f,1.9f,3.4f,5.0f,2.6f};
    for(int i=0;i<5;i++) blob[2+i]=(Blob){X[i],22,0.07f+0.01f*i,PH_[i], 505,375,WY[i],PH_[i], (int)R[i]};
    seeded=1;
}
static void update(float dt){ if(!seeded)seed(); g_t+=dt; }

/* Shade per pixel: 0 liquid, 1 edge, 2 middle, 3 core. */
static unsigned char LAVA[4][3];
#define FADE_S 30.0f
/* Set the lava colours for time g_t. The hue eases from one stop to the next, so it
 * lingers near each colour and never jumps. Returns 1 if anything changed. */
static int palette(void){
    static const float stop[4]={0,120,222,360};              /* red, green, blue, red */
    static const float sat[4]={0,0.86f,0.70f,0.42f}, val[4]={0,165,222,248};
    float u=g_t/FADE_S; u-=3*(int)(u/3); int k=(int)u; if(k>2)k=2; u-=k;
    float h=(stop[k]+(stop[k+1]-stop[k])*u*u*(3-2*u))/60.0f; int changed=0;
    for(int s=1;s<4;s++) for(int c=0;c<3;c++){
        float d=h-2*c; if(d<0)d=-d; if(d>3)d=6-d;            /* distance from this primary */
        float w=2-d; if(w<0)w=0; if(w>1)w=1;
        unsigned char v=(unsigned char)(val[s]*(1-sat[s]*(1-w))+0.5f);
        if(v!=LAVA[s][c]){ LAVA[s][c]=v; changed=1; } }
    return changed;
}
static void liquid(int screen,int y,unsigned char*rgb){      /* blue, with a green glow at the base */
    int a=(screen==1&&y>=380)?(y-380)*110/(PH-380):-1;
    rgb[0]=a<0?16:14; rgb[1]=a<0?18:30+a; rgb[2]=a<0?70:66+a/3;
}
static int cx_[NB],cy_[NB],inv_[NB];
static void place(void){
    for(int i=0;i<NB;i++){ cx_[i]=(int)(bx(i)+0.5f); cy_[i]=(int)(by(i)+0.5f); inv_[i]=(1<<24)/(blob[i].r*blob[i].r); }
}
/* Shades for one row of the 960-high world. Field is Q12: sum of (1-d2/r2)^2.
 * Returns 0 if no blob reaches the row (out is then all 0). */
static int shade_row(int wy,unsigned char*out){
    static unsigned short f[PW]; int any=0;
    for(int i=0;i<NB;i++){
        int dy=wy-cy_[i], left=blob[i].r*blob[i].r-dy*dy; if(left<=0) continue;
        if(!any){ memset(f,0,sizeof f); any=1; }
        int x0=cx_[i]-blob[i].r, x1=cx_[i]+blob[i].r; if(x0<0)x0=0; if(x1>PW-1)x1=PW-1;
        int dx=x0-cx_[i], q=left-dx*dx, inv=inv_[i];         /* q = r2-d2, stepped along the row */
        for(int x=x0;x<=x1;x++){ if(q>0){ int t=(q*inv)>>12; f[x]+=(t*t)>>12; } q-=2*dx+1; dx++; }
    }
    if(!any){ memset(out,0,PW); return 0; }
    for(int x=0;x<PW;x++){ int v=f[x]; out[x]= v<1720?0 : v<3277?1 : v<6349?2 : 3; }   /* .42 .80 1.55 */
    return 1;
}
#ifdef HOST_BUILD
static void render(Canvas*c,int screen){
    unsigned char s[PW],bg[3]; place(); palette();
    for(int y=0;y<PH;y++){ shade_row(screen*PH+y,s); liquid(screen,y,bg);
        for(int x=0;x<PW;x++){ const unsigned char*p=s[x]?LAVA[s[x]]:bg; c->px[y*PW+x]=rgb565(p[0],p[1],p[2]); } }
}
#ifndef NO_MAIN
int main(void){
    seed();
    Canvas t=canvas_new(PW,PH),b=canvas_new(PW,PH);
    for(int f=0;f<110;f++){ update(0.13f);
        render(&t,0);render(&b,1);
        char fn[64]; snprintf(fn,sizeof fn,"/tmp/lava_t_%03d.raw",f); gfx_save_raw(&t,fn);
        snprintf(fn,sizeof fn,"/tmp/lava_b_%03d.raw",f); gfx_save_raw(&b,fn); }
    printf("lava v3 done\n"); return 0;
}
#endif
#else
#include <signal.h>
#include <sys/prctl.h>
static int show_fps=0;
/* FBIOPAN_DISPLAY is what puts new pixels on the panel, and it blocks for ~36 ms.
 * One child per panel does it, so drawing never waits. They die with the parent. */
static void start_refresher(FB*f,const char*name){
    pid_t parent=getpid(); if(fork()!=0) return;
    prctl(PR_SET_PDEATHSIG,SIGKILL); if(getppid()!=parent) _exit(0);
    long t0=saver_now_ms();
    for(int n=1;;n++){
        f->var.yoffset=0; f->var.activate=0; ioctl(f->fd,FBIOPAN_DISPLAY,&f->var);
        struct timespec d={0,2000000L}; nanosleep(&d,0);
        if(show_fps&&n%100==0){ long t=saver_now_ms(); fprintf(stderr,"%s: %ld refreshes/s\n",name,100000L/(t-t0+1)); t0=t; }
    }
}
static void draw(FB*f,int screen,int recolour){
    static unsigned char prev[2][PH][PW], had[2][PH]; static int first[2]={1,1};
    unsigned char s[PW],bg[3];
    for(int y=0;y<PH;y++){
        int any=shade_row(screen*PH+y,s);
        if(!first[screen]&&!any&&!had[screen][y]) continue;
        had[screen][y]=any; liquid(screen,y,bg);
        unsigned char*pv=prev[screen][y],*d=f->mem+(long)y*f->line;
        for(int x=0;x<PW;x++) if(first[screen]||s[x]!=pv[x]||(recolour&&s[x])){
            const unsigned char*p=s[x]?LAVA[s[x]]:bg; pv[x]=s[x];
            d[x*3]=p[0]; d[x*3+1]=p[1]; d[x*3+2]=p[2]; }
    }
    first[screen]=0;
}
int main(void){
    show_fps=getenv("SAVER_FPS")!=0; seed();
    int evfd=open("/dev/input/event0",O_RDONLY|O_NONBLOCK);
    FB fb[2]; int ok[2]={fb_open(&fb[0],"/dev/fb0")==0,fb_open(&fb[1],"/dev/fb1")==0};
    if(kem_led_init()==0) kem_led_close();             /* init turns every light off */
    palette(); place(); for(int k=0;k<2;k++) if(ok[k]){ draw(&fb[k],k,0); start_refresher(&fb[k],k?"fb1":"fb0"); }
    long prev=saver_now_ms(),t0=prev; int n=0; unsigned tick=0;
    for(;;){
        struct input_event ev;
        while(evfd>=0&&read(evfd,&ev,sizeof ev)==(int)sizeof ev) if(ev.type==EV_KEY&&ev.value==1) return 0;
        long now=saver_now_ms(); float dt=(now-prev)/1000.0f; if(dt>0.1f)dt=0.1f; prev=now;
        update(dt); place();
        int rc=(++tick%4==0)&&palette();               /* small colour steps, ~7 a second */
        for(int k=0;k<2;k++) if(ok[k]) draw(&fb[k],k,rc);
        long used=saver_now_ms()-now;                  /* aim for 30 frames/s */
        struct timespec ts={0,(used<31?33-used:2)*1000000L}; nanosleep(&ts,0);
        if(show_fps&&++n==100){ long t=saver_now_ms(); fprintf(stderr,"drawn: %ld frames/s, last took %ld ms\n",100000L/(t-t0+1),used); t0=t; n=0; }
    }
}
#endif
