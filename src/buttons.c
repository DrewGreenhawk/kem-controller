/* buttons - home screen (Sidecar Hero rig). Two 320x480 panels.
 *   Bottom physical buttons "1"/"2" (last two codes in KEYMAP_ALL, idx 14/15)
 *   launch the games: 1 -> Sidecar Hero (rc 42), 2 -> Doom (rc 43).
 *   The 14 side buttons (idx 0..13; 0..6 on fb0, 7..13 on fb1) light their
 *   indicator when pressed, confirming they work.
 */
#include "gfx.h"
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include <linux/input.h>
#define PW 320
#define PH 480
#define KMAX 1024
static int keymap[KMAX];
int main(int argc,char**argv){
    const char*mapcsv=argc>2?argv[2]:0;
    for(int i=0;i<KMAX;i++)keymap[i]=-1;
    if(mapcsv){int idx=0;const char*p=mapcsv;while(*p&&idx<16){int kc=atoi(p);
        if(kc>=0&&kc<KMAX)keymap[kc]=idx;idx++;while(*p&&*p!=',')p++;if(*p==',')p++;}}
    int evfd=open("/dev/input/event0",O_RDONLY|O_NONBLOCK);
    FB fb0,fb1; int h0=(fb_open(&fb0,"/dev/fb0")==0),h1=(fb_open(&fb1,"/dev/fb1")==0);
    Canvas ca=canvas_new(PW,PH),cb=canvas_new(PW,PH);
    int held[16]; for(int i=0;i<16;i++)held[i]=0;
    uint16_t BG=rgb565(8,8,12),SW=rgb565(45,95,215),DM=rgb565(45,170,70),
             WHITE=rgb565(240,240,250),DIM=rgb565(28,28,38),EDGE=rgb565(70,70,92),
             LIT=rgb565(235,60,60),SWD=rgb565(18,42,100),DMD=rgb565(20,80,36),
             LBL=rgb565(120,120,145);
    for(;;){
        struct input_event ev;
        while(evfd>=0&&read(evfd,&ev,sizeof ev)==(int)sizeof ev){
            if(ev.type!=EV_KEY||ev.code>=KMAX)continue;
            int idx=keymap[ev.code]; if(idx<0)continue;
            if(ev.value==1){
                if(idx==14){free(0);return 42;}   /* button "1" -> Sidecar Hero */
                if(idx==15){return 43;}            /* button "2" -> Doom         */
                if(idx<14)held[idx]=8;
            }
        }
        for(int i=0;i<16;i++)if(held[i]>0)held[i]--;
        for(int s=0;s<2;s++){
            Canvas*c=s?&cb:&ca; gfx_clear(c,BG);
            /* Sidecar Hero tile */
            gfx_fillrect(c,18,38,PW-36,118,SWD);
            gfx_hline(c,18,PW-18,38,SW);gfx_hline(c,18,PW-18,156,SW);
            gfx_vline(c,18,38,156,SW);gfx_vline(c,PW-18,38,156,SW);
            gfx_text(c,40,74,"SIDECAR",3,WHITE);
            gfx_text(c,40,108,"HERO",3,WHITE);
            gfx_fillcircle(c,PW-50,97,22,SW);gfx_number(c,PW-57,84,1,4,WHITE);
            /* Doom tile */
            gfx_fillrect(c,18,180,PW-36,110,DMD);
            gfx_hline(c,18,PW-18,180,DM);gfx_hline(c,18,PW-18,290,DM);
            gfx_vline(c,18,180,290,DM);gfx_vline(c,PW-18,180,290,DM);
            gfx_text(c,40,214,"DOOM",4,WHITE);
            gfx_fillcircle(c,PW-50,235,22,DM);gfx_number(c,PW-57,222,2,4,WHITE);
            /* 7 side-button indicators */
            gfx_text(c,18,312,"BUTTONS",2,LBL);
            int bw=(PW-36-6*6)/7, by=340, bh=120;
            for(int r=0;r<7;r++){int gi=s*7+r;int x=18+r*(bw+6);int lit=held[gi]>0;
                gfx_fillrect(c,x,by,bw,bh,lit?LIT:DIM);
                gfx_hline(c,x,x+bw,by,EDGE);gfx_hline(c,x,x+bw,by+bh,EDGE);
                gfx_vline(c,x,by,by+bh,EDGE);gfx_vline(c,x+bw,by,by+bh,EDGE);
                gfx_number(c,x+bw/2-6,by+bh/2-7,r+1,2,lit?WHITE:EDGE);}
        }
        if(h0)fb_blit(&fb0,&ca);if(h1)fb_blit(&fb1,&cb);
        {struct timespec ts={0,33000000L};nanosleep(&ts,0);}
    }
    return 0;
}
