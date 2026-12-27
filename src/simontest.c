#include <stdio.h>
#include "simon_core.h"
static int pass=0,fail=0;
static void ok(const char*n,int c){printf("  [%s] %s\n",c?"PASS":"FAIL",n);if(c)pass++;else fail++;}
int main(void){
    printf("Simon logic test (%d pads)\n",SIM_PADS);
    SimGame g; sim_new(&g);
    printf("\n1) Correct full replay advances through rounds:\n");
    srand(1); int good=1;
    for(int round=1;round<=30;round++){
        sim_add(&g);                             /* now len==round */
        if(g.len!=round)good=0;
        for(int i=0;i<g.len;i++){
            int r=sim_input(&g,g.seq[i]);
            int expect=(i==g.len-1)?2:1;
            if(r!=expect)good=0;
        }
    }
    ok("30 rounds, replaying the exact sequence always advances", good);

    printf("\n2) A wrong press ends the game:\n");
    sim_new(&g); srand(5); sim_add(&g); sim_add(&g); sim_add(&g);  /* len 3 */
    int wrongpad=(g.seq[0]+1)%SIM_PADS;
    ok("wrong first press returns -1", sim_input(&g,wrongpad)==-1);

    printf("\n3) Wrong press MIDWAY ends it (not just first):\n");
    sim_new(&g); srand(9); for(int i=0;i<5;i++)sim_add(&g);
    sim_input(&g,g.seq[0]); sim_input(&g,g.seq[1]);
    int bad=(g.seq[2]+3)%SIM_PADS; while(bad==g.seq[2])bad=(bad+1)%SIM_PADS;
    ok("correct, correct, then wrong -> -1", sim_input(&g,bad)==-1);

    printf("\n4) Sequence only grows, pads in range:\n");
    sim_new(&g); srand(123); int ir=1,grow=1,prev=0;
    for(int r=0;r<50;r++){ sim_add(&g); if(g.len!=prev+1)grow=0; prev=g.len;
        for(int i=0;i<g.len;i++) if(g.seq[i]>=SIM_PADS) ir=0; }
    ok("length grows by exactly 1 each round", grow);
    ok("every pad index is within range", ir);

    printf("\n==== %d passed, %d failed ====\n",pass,fail);
    return fail?1:0;
}
