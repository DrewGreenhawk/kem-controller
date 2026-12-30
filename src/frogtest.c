#include <stdio.h>
#include "frogger_core.h"
static int pass=0,fail=0;
static void ok(const char*n,int c){printf("  [%s] %s\n",c?"PASS":"FAIL",n);if(c)pass++;else fail++;}
int main(void){
    Frog f;
    printf("Frogger logic test\n\n");
    fr_init(&f);
    ok("init: 3 lives, at start row, playing", f.lives==3&&f.frow==NLANES-1&&f.state==ST_PLAY);

    fr_init(&f); int r=f.frow; fr_hop(&f,HOP_UP);
    ok("hop up moves one row toward home", f.frow==r-1);
    fr_hop(&f,HOP_LEFT); /* just shouldn't crash / clamps */
    ok("hop left stays in bounds", f.fx>=FROG_W/2.0f);

    /* road collision: put frog on a road lane with a car right on it */
    fr_init(&f); f.frow=9; f.fx=150; f.lane[9].type=L_ROAD; f.lane[9].n=1; f.lane[9].ew=42;
    f.lane[9].v=0; f.lane[9].e[0].x=150-10;             /* car overlaps frog */
    int lv=f.lives; fr_step(&f,0.016f);
    ok("a car on the frog's lane kills (life lost)", f.lives==lv-1);

    /* river drown: frog on river lane, no log under it */
    fr_init(&f); f.frow=3; f.fx=150; f.lane[3].type=L_RIVER; f.lane[3].n=1; f.lane[3].ew=60;
    f.lane[3].v=0; f.lane[3].e[0].x=0;                  /* log far left, not under frog */
    lv=f.lives; fr_step(&f,0.016f);
    ok("open water with no log drowns the frog", f.lives==lv-1);

    /* river carry: frog on a log moves with it */
    fr_init(&f); f.frow=3; f.fx=150; f.lane[3].type=L_RIVER; f.lane[3].n=1; f.lane[3].ew=90;
    f.lane[3].v=60; f.lane[3].e[0].x=120;              /* log spans 120..210, frog at 150 */
    lv=f.lives; float x0=f.fx; fr_step(&f,0.1f);
    ok("standing on a log, the frog is carried and survives", f.lives==lv && f.fx>x0);

    /* reach a free home bay */
    fr_init(&f); f.frow=1; f.fx=FR_W/2.0f;             /* just below home, center bay */
    int got=fr_hop(&f,HOP_UP);
    ok("hopping into a free home bay scores and fills it", got==1 && f.home[HOMES/2]==1 && f.frow==f.start_row);

    /* win when all bays filled */
    fr_init(&f); for(int i=0;i<HOMES;i++)f.home[i]=1; f.home[0]=0; f.frow=1;
    f.fx=0+ (FR_W/(HOMES*2));                           /* aim at bay 0 */
    fr_hop(&f,HOP_UP);
    ok("filling the last bay wins the game", f.state==ST_WIN);

    /* lose all lives -> game over */
    fr_init(&f); f.lives=1; f.frow=9; f.fx=150; f.lane[9].type=L_ROAD; f.lane[9].n=1;
    f.lane[9].ew=42; f.lane[9].v=0; f.lane[9].e[0].x=150;
    fr_step(&f,0.016f);
    ok("losing the last life ends the game", f.state==ST_DEAD);

    printf("\n==== %d passed, %d failed ====\n",pass,fail);
    return fail?1:0;
}
