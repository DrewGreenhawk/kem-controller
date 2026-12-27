/* Shared Sidecar Hero core logic -- included by BOTH the device game (swarm2.c)
 * and the host logic test (simtest.c), so the test exercises the real code. */
#ifndef SIDECAR_CORE_H
#define SIDECAR_CORE_H
#include <stdlib.h>
#include <math.h>
#define SC_NLANES 14
#define SC_PER    7
#define SC_PW     320
#define SC_ZONE_X 248
#define SC_ZONE_W 48
#define SC_DOTR   19
#define SC_MAXDOTS 160
#define SC_LIVES  5
typedef struct { int active; int lane; float x; } ScDot;

static void sc_parse_map(const char*csv,int*lanecode,int*codelane){
    for(int i=0;i<1024;i++) codelane[i]=-1;
    for(int i=0;i<SC_NLANES;i++) lanecode[i]=-1;
    if(!csv) return;
    int i=0; const char*p=csv;
    while(*p && i<SC_NLANES){ int kc=atoi(p); lanecode[i]=kc;
        if(kc>=0&&kc<1024) codelane[kc]=i; i++;
        while(*p&&*p!=',')p++; if(*p==',')p++; }
}
/* a key press. returns 1=hit, 0=mispress(life lost), -1=not a lane key / restart */
static int sc_press(int code,ScDot*dots,const int*codelane,int*lives,int*over){
    int lane=(code>=0&&code<1024)?codelane[code]:-1;
    if(lane<0) return -1;
    if(*over){ *lives=SC_LIVES; *over=0; for(int i=0;i<SC_MAXDOTS;i++)dots[i].active=0; return -1; }
    int hit=-1;
    for(int i=0;i<SC_MAXDOTS;i++) if(dots[i].active && dots[i].lane==lane){
        int dx=(int)dots[i].x;
        if(dx>=SC_ZONE_X-SC_DOTR && dx<=SC_ZONE_X+SC_ZONE_W+SC_DOTR){ hit=i; break; } }
    if(hit>=0){ dots[hit].active=0; return 1; }
    if(--(*lives)<=0){ *lives=0; *over=1; }
    return 0;
}
/* fall speed (px/frame) as a function of successful hits:
 * brisk from the start, +8% every 5 hits, capped. */
#define SC_SPEED_BASE 300.0f  /* px per SECOND (time-based -> smooth at any frame rate) */
#define SC_SPEED_CAP  640.0f
static float sc_speed(int hits){
    float s = SC_SPEED_BASE * powf(1.06f, (float)(hits/5));  /* +6% every 5 hits */
    return s > SC_SPEED_CAP ? SC_SPEED_CAP : s;
}
/* advance all dots one frame; a dot past the right edge is a miss (life lost). */
static int sc_advance(ScDot*dots,float speed,int*lives,int*over){
    int missed=0;
    for(int i=0;i<SC_MAXDOTS;i++){ if(!dots[i].active)continue; dots[i].x+=speed;
        if(dots[i].x>SC_PW+SC_DOTR){ dots[i].active=0; missed++; if(--(*lives)<=0){*lives=0;*over=1;} } }
    return missed;
}
#endif
