/* Sidecar Hero - rhythm game. Portrait 320x480 per screen; the side buttons are
 * a vertical column on the RIGHT of each screen. 7 horizontal lanes per screen,
 * aligned to those buttons. Dots fly LEFT->RIGHT into the hit zone by the buttons;
 * press that lane's button while its dot is in the zone to pop it.
 *   - mispress or a dot exiting the right edge unhit costs a life (5 lives).
 *   - button "2" (code 516) quits; game over -> any lane restarts.
 * Motion is TIME-BASED (px/second) so it stays smooth at any frame rate.
 * fb0 = lanes 0..6, fb1 = lanes 7..13.  Lane i fired by lanecode[i] (argv[2]).
 * Held sideways, so title/lives/hits are drawn rotated (upright when turned).
 * Core hit/advance logic lives in sidecar_core.h (shared with the host test). */
#include "gfx.h"
#include "sidecar_core.h"
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include <linux/input.h>
#define PH 480
static ScDot dots[SC_MAXDOTS];
static int lanecode[SC_NLANES], codelane[1024];
static uint16_t lanecol(int j){static const unsigned char C[7][3]={
    {255,70,70},{255,160,40},{245,225,55},{80,220,100},{70,180,255},{160,120,255},{255,95,205}};
    j%=SC_PER;return rgb565(C[j][0],C[j][1],C[j][2]);}
static int lane_y(int r){int lh=PH/SC_PER;return r*lh+lh/2;}
static void render(Canvas*c,int s,int lives,int over,int hits){
    int lh=PH/SC_PER;
    gfx_clear(c,rgb565(8,8,14));
    for(int r=0;r<SC_PER;r++){
        int cy=lane_y(r), top=r*lh;
        gfx_fillrect(c,0,top,SC_PW,lh-2,rgb565(16,16,26));
        gfx_fillrect(c,SC_ZONE_X,top+4,SC_ZONE_W,lh-10,over?rgb565(90,20,20):rgb565(44,44,66));
        gfx_vline(c,SC_ZONE_X,top,top+lh,rgb565(205,205,225));
        gfx_vline(c,SC_ZONE_X+SC_ZONE_W,top,top+lh,rgb565(205,205,225));
        gfx_fillcircle(c,SC_ZONE_X+SC_ZONE_W/2,cy,14,lanecol(r));
    }
    for(int i=0;i<SC_MAXDOTS;i++){
        if(!dots[i].active||dots[i].lane/SC_PER!=s)continue;
        int r=dots[i].lane%SC_PER;
        gfx_fillcircle(c,(int)dots[i].x,lane_y(r),SC_DOTR,lanecol(r));
    }
    /* sideways-upright HUD: hits top-left, title top-center, lives top-right */
    gfx_number_rot(c,4,438,hits,2,rgb565(110,220,120),0);
    gfx_text_rot(c,4,168,"SIDECAR HERO",2,rgb565(120,120,145),0);
    gfx_number_rot(c,4,12,lives,2,over?rgb565(255,70,70):rgb565(235,235,250),0);
    if(over) gfx_text_rot(c,153,186,"GAME OVER",2,rgb565(255,80,80),0);
}
int main(int argc,char**argv){
    sc_parse_map(argc>2?argv[2]:0,lanecode,codelane);
    int evfd=open("/dev/input/event0",O_RDONLY|O_NONBLOCK);
    FB fb0,fb1;int h0=(fb_open(&fb0,"/dev/fb0")==0),h1=(fb_open(&fb1,"/dev/fb1")==0);
    Canvas ca=canvas_new(SC_PW,PH),cb=canvas_new(SC_PW,PH);
    srand((unsigned)time(0));
    int lives=SC_LIVES, over=0, hits=0;
    float gt=0.0f, spawn_acc=0.0f;
    struct timespec prev; clock_gettime(CLOCK_MONOTONIC,&prev);
    for(;;){
        struct timespec now; clock_gettime(CLOCK_MONOTONIC,&now);
        float dt=(now.tv_sec-prev.tv_sec)+(now.tv_nsec-prev.tv_nsec)/1e9f; prev=now;
        if(dt>0.1f)dt=0.1f; if(dt<0.0f)dt=0.0f;
        struct input_event ev;
        while(evfd>=0&&read(evfd,&ev,sizeof ev)==(int)sizeof ev){
            if(ev.type!=EV_KEY||ev.value!=1)continue;
            if(ev.code==516){ return 0; }                 /* button "2" quits */
            int wasover=over;
            int res=sc_press(ev.code,dots,codelane,&lives,&over);
            if(wasover&&!over){ hits=0; gt=0.0f; spawn_acc=0.0f; }   /* restarted */
            else if(res==1) hits++;                                  /* successful hit */
        }
        if(!over){
            gt+=dt;
            sc_advance(dots, sc_speed(hits)*dt, &lives,&over);        /* px = px/s * dt */
            float interval=0.9f-gt*0.03f; if(interval<0.35f)interval=0.35f;
            spawn_acc+=dt;
            if(spawn_acc>=interval){ spawn_acc=0.0f;
                for(int i=0;i<SC_MAXDOTS;i++) if(!dots[i].active){
                    dots[i].active=1; dots[i].lane=rand()%SC_NLANES; dots[i].x=-SC_DOTR; break; } }
        }
        render(&ca,0,lives,over,hits); render(&cb,1,lives,over,hits);
        if(h0)fb_blit(&fb0,&ca); if(h1)fb_blit(&fb1,&cb);
        {struct timespec ts={0,4000000L};nanosleep(&ts,0);}          /* tiny cap, allow high FPS */
    }
    return 0;
}
