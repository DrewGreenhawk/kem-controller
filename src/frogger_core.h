/* Frogger core -- pure logic, no graphics (host-testable).
 * Dual-screen world, 13 lanes stacked top->bottom:
 *   row 0      HOME  (5 bays)
 *   rows 1-5   RIVER (hop on logs; water = drown)
 *   row 6      MEDIAN (safe)              <- bottom of the top screen (fb0)
 *   rows 7-11  ROAD  (dodge cars)
 *   row 12     START (safe)               <- bottom of the bottom screen (fb1)
 * Top screen (fb0) draws rows 0-6, bottom screen (fb1) draws rows 7-12.
 * Frog hops in a grid: up/down change row, left/right nudge x by HOP.
 * All positions in pixels so logs can carry the frog smoothly. */
#ifndef FROGGER_CORE_H
#define FROGGER_CORE_H
#define FR_W      320
#define NLANES    13
#define MAXENT    6
#define HOP       32          /* horizontal hop distance (px) */
#define FROG_W    24
#define HOMES     5
#define FR_TOPROWS 7          /* rows 0..6 on fb0; 7..12 on fb1 */

enum { L_SAFE=0, L_ROAD, L_RIVER, L_HOME };
enum { ST_PLAY=0, ST_DEAD, ST_WIN };
enum { HOP_UP=0, HOP_DOWN, HOP_LEFT, HOP_RIGHT };

typedef struct { float x; } Ent;                  /* left-x; width = lane.ew */
typedef struct { int type, n, ew; float v; Ent e[MAXENT]; } Lane;  /* v = px/sec, signed */
typedef struct {
    Lane lane[NLANES];
    float fx;            /* frog center x (px) */
    int   frow;          /* frog row 0..NLANES-1 */
    int   lives, score;
    int   home[HOMES];   /* 1 = bay filled */
    int   state;
    int   start_row; float start_fx;
} Frog;

static void fr_respawn(Frog*f){ f->frow=f->start_row; f->fx=f->start_fx; }
static void fr_die(Frog*f){ if(--f->lives<=0) f->state=ST_DEAD; else fr_respawn(f); }

static void fr_init(Frog*f){
    static const int types[NLANES]={L_HOME,L_RIVER,L_RIVER,L_RIVER,L_RIVER,L_RIVER,
                                    L_SAFE,L_ROAD,L_ROAD,L_ROAD,L_ROAD,L_ROAD,L_SAFE};
    for(int r=0;r<NLANES;r++){
        Lane*L=&f->lane[r]; L->type=types[r];
        if(L->type==L_ROAD){  L->ew=42; L->n=3; L->v=((r&1)?1:-1)*(46.0f+r*7); }
        else if(L->type==L_RIVER){ L->ew=72; L->n=3; L->v=((r&1)?-1:1)*(34.0f+r*6); }
        else { L->n=0; L->v=0; L->ew=0; }
        for(int i=0;i<L->n;i++) L->e[i].x=(float)(i*(FR_W/ (L->n>0?L->n:1)) + (r*17%40));
    }
    for(int i=0;i<HOMES;i++) f->home[i]=0;
    f->lives=3; f->score=0; f->state=ST_PLAY;
    f->start_row=NLANES-1; f->start_fx=FR_W/2.0f;
    fr_respawn(f);
}

/* overlap test for the frog center-box vs an entity [ex, ex+ew) */
static int fr_overlap(float fx,float ex,int ew){
    return (fx+FROG_W/2.0f > ex) && (fx-FROG_W/2.0f < ex+ew);
}

/* advance obstacles by dt seconds; carry frog on a log; resolve collisions */
static void fr_step(Frog*f,float dt){
    if(f->state!=ST_PLAY) return;
    for(int r=0;r<NLANES;r++){
        Lane*L=&f->lane[r]; if(!L->n) continue;
        float span=FR_W+L->ew;
        for(int i=0;i<L->n;i++){
            L->e[i].x += L->v*dt;
            if(L->e[i].x >  FR_W)  L->e[i].x -= span;
            if(L->e[i].x < -L->ew) L->e[i].x += span;
        }
    }
    Lane*FL=&f->lane[f->frow];
    if(FL->type==L_ROAD){
        for(int i=0;i<FL->n;i++) if(fr_overlap(f->fx,FL->e[i].x,FL->ew)){ fr_die(f); return; }
    } else if(FL->type==L_RIVER){
        int on=0;
        for(int i=0;i<FL->n;i++) if(f->fx>FL->e[i].x && f->fx<FL->e[i].x+FL->ew){ on=1; break; }
        if(!on){ fr_die(f); return; }                 /* drowned */
        f->fx += FL->v*dt;                             /* ride the log */
        if(f->fx<FROG_W/2.0f || f->fx>FR_W-FROG_W/2.0f){ fr_die(f); return; } /* carried off */
    }
}

/* returns 1 if this hop reached a fresh home bay (caller may add bonus/fx) */
static int fr_hop(Frog*f,int dir){
    if(f->state!=ST_PLAY) return 0;
    if(dir==HOP_LEFT)  f->fx-=HOP;
    if(dir==HOP_RIGHT) f->fx+=HOP;
    if(dir==HOP_UP   && f->frow>0)        { f->frow--; f->score+=1; }
    if(dir==HOP_DOWN && f->frow<NLANES-1)   f->frow++;
    if(f->fx<FROG_W/2.0f)        f->fx=FROG_W/2.0f;
    if(f->fx>FR_W-FROG_W/2.0f)   f->fx=FR_W-FROG_W/2.0f;
    if(f->frow==0){                                    /* entered HOME row */
        int bay=(int)(f->fx*HOMES/FR_W); if(bay<0)bay=0; if(bay>=HOMES)bay=HOMES-1;
        if(!f->home[bay]){
            f->home[bay]=1; f->score+=50;
            int all=1; for(int i=0;i<HOMES;i++) if(!f->home[i]) all=0;
            if(all) f->state=ST_WIN; else fr_respawn(f);
            return 1;
        }
        fr_respawn(f);                                 /* bay taken / missed: back to start */
    }
    return 0;
}
#endif
