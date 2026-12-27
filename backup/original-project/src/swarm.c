/* Swarm - colored balls fall down per-key columns; hit the column's key
 * as the ball reaches the timing line. Miss = lose a life. Speeds up.
 *
 * Device:  reads /dev/input/event0, draws to /dev/fb0 (rotated landscape).
 * Test:    SWARM_FRAMES=N SWARM_SCRIPT=file SWARM_OUT=dir  -> dumps raw frames,
 *          scripted key presses, deterministic seed. No device needed.
 */
#include "gfx.h"
#include <time.h>
#include <stdlib.h>
#include <string.h>
#ifndef HOST_BUILD
#include <fcntl.h>
#include <unistd.h>
#include <linux/input.h>
#endif

#define GW 960
#define GH 320
#define MAXBALLS 64
#define LIVES0 5

typedef struct { int active; int col; float y; uint16_t col565; } Ball;

static uint16_t PALETTE[10];
static int NPAL;

static void init_palette(void){
    int cols[][3]={{235,60,60},{70,110,235},{70,200,110},{240,200,50},
                   {220,90,210},{60,200,220},{245,140,40},{150,90,230},
                   {240,240,240},{250,100,150}};
    NPAL=10; for(int i=0;i<NPAL;i++) PALETTE[i]=rgb565(cols[i][0],cols[i][1],cols[i][2]);
}

/* ---------- input ----------
 * fills pressed[col]=1 for keys that went down since last poll. */
#ifndef HOST_BUILD
static int ev_fd=-1;
static int *keymap=0; /* keycode -> column, or -1 */
static int keymap_n=0;
static void input_open(int ncols,const char*mapcsv){
    ev_fd=open("/dev/input/event0",O_RDONLY|O_NONBLOCK);
    keymap_n=256; keymap=malloc(sizeof(int)*keymap_n);
    for(int i=0;i<keymap_n;i++) keymap[i]=-1;
    /* mapcsv: comma list of keycodes, position = column. If null, guess 1..ncols */
    if(mapcsv){ int col=0; const char*p=mapcsv;
        while(*p&&col<ncols){ int kc=atoi(p); if(kc>=0&&kc<keymap_n) keymap[kc]=col;
            col++; while(*p&&*p!=',')p++; if(*p==',')p++; }
    } else { for(int c=0;c<ncols;c++){ int kc=2+c; if(kc<keymap_n) keymap[kc]=c; } }
}
static void input_poll(int*pressed,int ncols){
    for(int c=0;c<ncols;c++) pressed[c]=0;
    if(ev_fd<0) return;
    struct input_event ev;
    while(read(ev_fd,&ev,sizeof ev)==sizeof ev){
        if(ev.type==EV_KEY && ev.value==1 && ev.code<keymap_n){
            int c=keymap[ev.code]; if(c>=0&&c<ncols) pressed[c]=1;
        }
    }
}
#else
/* scripted: lines "frame col" */
typedef struct{int f,c;} Scr; static Scr scr[4096]; static int scrn=0;
static void input_open(int ncols,const char*mapcsv){(void)ncols;(void)mapcsv;
    const char*f=getenv("SWARM_SCRIPT"); if(!f) return;
    FILE*fp=fopen(f,"r"); if(!fp) return; int a,b;
    while(fscanf(fp,"%d %d",&a,&b)==2 && scrn<4096){ scr[scrn].f=a; scr[scrn].c=b; scrn++; }
    fclose(fp);
}
static int g_frame=0;
static void input_poll(int*pressed,int ncols){
    for(int c=0;c<ncols;c++) pressed[c]=0;
    for(int i=0;i<scrn;i++) if(scr[i].f==g_frame && scr[i].c<ncols) pressed[scr[i].c]=1;
}
#endif

int main(int argc,char**argv){
    int ncols = argc>1?atoi(argv[1]):8; if(ncols<1)ncols=1; if(ncols>24)ncols=24;
    const char*mapcsv = argc>2?argv[2]:0;
    init_palette();
    unsigned seed = getenv("SWARM_SEED")?atoi(getenv("SWARM_SEED")):(unsigned)time(0);
    srand(seed);

    Canvas cv = canvas_new(GW,GH);
    Ball balls[MAXBALLS]; memset(balls,0,sizeof balls);
    int score=0, lives=LIVES0, over=0;
    float speed=2.2f, spawn_i=28.0f; int spawn_t=0;
    int line = GH-46, window=20;
    int colw = GW/ncols;
    int flash_g[24]={0}, flash_r[24]={0};
    int *pressed = calloc(ncols,sizeof(int));

    input_open(ncols,mapcsv);

    int headless = getenv("SWARM_FRAMES")!=0;
    int maxframes = headless?atoi(getenv("SWARM_FRAMES")):-1;
    const char*outdir = getenv("SWARM_OUT");
    int flip = getenv("SWARM_FLIP")?1:0;
#ifndef HOST_BUILD
    FB fb; int have_fb = (fb_open(&fb)==0);
#endif

    for(int frame=0;;frame++){
#ifdef HOST_BUILD
        g_frame=frame;
#endif
        if(maxframes>=0 && frame>=maxframes) break;

        /* ---- input ---- */
        input_poll(pressed,ncols);
        if(getenv("SWARM_AUTO")){ /* test: auto-hit any ball in the window */
            for(int i=0;i<MAXBALLS;i++) if(balls[i].active){
                float d=balls[i].y-line; if(d>=-window && d<=window) pressed[balls[i].col]=1; }
        }

        if(!over){
            /* spawn */
            if(++spawn_t >= (int)spawn_i){ spawn_t=0;
                for(int i=0;i<MAXBALLS;i++) if(!balls[i].active){
                    balls[i].active=1; balls[i].col=rand()%ncols; balls[i].y=0;
                    balls[i].col565=PALETTE[rand()%NPAL]; break; }
            }
            /* presses -> hits */
            for(int c=0;c<ncols;c++) if(pressed[c]){
                int best=-1; float bd=1e9f;
                for(int i=0;i<MAXBALLS;i++) if(balls[i].active && balls[i].col==c){
                    float d=fabsf(balls[i].y-line); if(d<=window && d<bd){bd=d;best=i;}
                }
                if(best>=0){ balls[best].active=0; score+=100; flash_g[c]=6; }
            }
            /* move + misses */
            for(int i=0;i<MAXBALLS;i++) if(balls[i].active){
                balls[i].y += speed;
                if(balls[i].y > line+window){ balls[i].active=0; lives--; flash_r[balls[i].col]=6;
                    if(lives<=0) over=1; }
            }
            /* level ramp */
            int level = score/1000;
            speed = 2.2f + 0.18f*level;
            spawn_i = 28.0f - 1.3f*level; if(spawn_i<9) spawn_i=9;
        }

        /* ---- render ---- */
        gfx_clear(&cv, rgb565(8,8,12));
        for(int c=0;c<ncols;c++){
            int cx=c*colw+colw/2;
            uint16_t g = flash_g[c]>0?rgb565(40,90,40): flash_r[c]>0?rgb565(90,30,30): rgb565(30,30,40);
            gfx_vline(&cv,cx,6,line,g);                       /* column guide */
        }
        gfx_fillrect(&cv,0,line-1,GW,3, rgb565(120,120,140)); /* timing bar */
        gfx_fillrect(&cv,0,line-window,GW,1, rgb565(45,45,60));
        gfx_fillrect(&cv,0,line+window,GW,1, rgb565(45,45,60));
        for(int i=0;i<MAXBALLS;i++) if(balls[i].active){
            int cx=balls[i].col*colw+colw/2;
            int r = colw/2-6; if(r<8)r=8; if(r>26)r=26;
            gfx_fillcircle(&cv,cx,(int)balls[i].y,r,balls[i].col565);
        }
        gfx_number(&cv,8,8,score,3,rgb565(230,230,240));      /* score */
        for(int l=0;l<lives;l++) gfx_fillcircle(&cv,GW-16-l*20,16,7,rgb565(230,70,70));
        for(int c=0;c<ncols;c++){ if(flash_g[c]>0)flash_g[c]--; if(flash_r[c]>0)flash_r[c]--; }
        if(over) gfx_fillrect(&cv,GW/2-120,GH/2-30,240,60,rgb565(120,20,20));

        /* ---- present ---- */
        if(outdir){ char p[256]; snprintf(p,sizeof p,"%s/f%04d.raw",outdir,frame); gfx_save_raw(&cv,p); }
#ifndef HOST_BUILD
        else if(have_fb){ fb_present(&fb,&cv,flip); }
        if(!headless){ struct timespec ts={0,33000000L}; nanosleep(&ts,0);
            if(over){ struct timespec t2={2,0}; nanosleep(&t2,0); break; } }
#else
        if(over && !headless) break;
#endif
    }
    printf("swarm end: score=%d lives=%d frames_over=%d\n",score,lives,over);
    return 0;
}
