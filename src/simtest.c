#include <stdio.h>
#include <string.h>
#include "sidecar_core.h"
static ScDot dots[SC_MAXDOTS];
static int lanecode[SC_NLANES], codelane[1024];
static const char*MAP="521,113,59,182,119,523,234,514,115,158,114,513,352,139";
static int pass=0, fail=0;
static void ok(const char*n,int cond){ printf("  [%s] %s\n", cond?"PASS":"FAIL", n); if(cond)pass++; else fail++; }
static void clear(){ for(int i=0;i<SC_MAXDOTS;i++)dots[i].active=0; }
int main(void){
    sc_parse_map(MAP,lanecode,codelane);
    printf("Sidecar Hero logic test (zone x=%d..%d, dotR=%d)\n",SC_ZONE_X,SC_ZONE_X+SC_ZONE_W,SC_DOTR);

    printf("\n1) Correct, in-zone hit registers on EVERY lane:\n");
    int allhit=1;
    for(int L=0;L<SC_NLANES;L++){
        clear(); int lives=SC_LIVES, over=0;
        dots[0].active=1; dots[0].lane=L; dots[0].x=SC_ZONE_X+SC_ZONE_W/2;
        int r=sc_press(lanecode[L],dots,codelane,&lives,&over);
        int good=(r==1 && !dots[0].active && lives==SC_LIVES && !over);
        if(!good){ printf("     lane %d code %d -> r=%d lives=%d active=%d\n",L,lanecode[L],r,lives,dots[0].active); allhit=0; }
    }
    ok("all 14 lanes pop their dot on a correct in-zone press, no life lost", allhit);

    printf("\n2) Pressing the WRONG lane's button does not pop another lane's dot:\n");
    clear(); int lv=SC_LIVES, ov=0;
    dots[0].active=1; dots[0].lane=3; dots[0].x=SC_ZONE_X+10;      /* dot in lane 3 */
    int r=sc_press(lanecode[7],dots,codelane,&lv,&ov);            /* press lane 7 */
    ok("lane-7 press leaves lane-3 dot alive and costs a life", r==0 && dots[0].active && lv==SC_LIVES-1);

    printf("\n3) Correct lane but dot NOT yet in the zone = mispress (no false hit):\n");
    clear(); lv=SC_LIVES; ov=0;
    dots[0].active=1; dots[0].lane=5; dots[0].x=60;              /* far left */
    r=sc_press(lanecode[5],dots,codelane,&lv,&ov);
    ok("early press misses, dot stays, life lost", r==0 && dots[0].active && lv==SC_LIVES-1);

    printf("\n4) Zone boundary behaviour:\n");
    clear(); lv=SC_LIVES; ov=0; dots[0].active=1; dots[0].lane=2; dots[0].x=SC_ZONE_X-SC_DOTR;
    ok("dot just entering zone (x=ZONE_X-DOTR) counts", sc_press(lanecode[2],dots,codelane,&lv,&ov)==1);
    clear(); lv=SC_LIVES; ov=0; dots[0].active=1; dots[0].lane=2; dots[0].x=SC_ZONE_X+SC_ZONE_W+SC_DOTR;
    ok("dot just leaving zone (x=ZONE_X+W+DOTR) counts", sc_press(lanecode[2],dots,codelane,&lv,&ov)==1);
    clear(); lv=SC_LIVES; ov=0; dots[0].active=1; dots[0].lane=2; dots[0].x=SC_ZONE_X-SC_DOTR-5;
    ok("dot still too far left does NOT count", sc_press(lanecode[2],dots,codelane,&lv,&ov)==0);

    printf("\n5) A dot that flies past the buttons unhit costs a life:\n");
    clear(); lv=SC_LIVES; ov=0; dots[0].active=1; dots[0].lane=9; dots[0].x=SC_ZONE_X;
    int miss=0; for(int f=0;f<200 && dots[0].active;f++) miss+=sc_advance(dots,9.0f,&lv,&ov);
    ok("unhit dot eventually missed, one life lost", miss==1 && !dots[0].active && lv==SC_LIVES-1);

    printf("\n6) Two dots, two lanes -- press one, only that one pops:\n");
    clear(); lv=SC_LIVES; ov=0;
    dots[0].active=1; dots[0].lane=1;  dots[0].x=SC_ZONE_X+5;
    dots[1].active=1; dots[1].lane=12; dots[1].x=SC_ZONE_X+5;
    r=sc_press(lanecode[1],dots,codelane,&lv,&ov);
    ok("lane-1 press pops lane-1 dot only, lane-12 dot survives, no life lost",
       r==1 && !dots[0].active && dots[1].active && lv==SC_LIVES);

    printf("\n7) 5 bad presses end the game:\n");
    clear(); lv=SC_LIVES; ov=0;
    for(int k=0;k<5;k++) sc_press(lanecode[0],dots,codelane,&lv,&ov);
    ok("game over after 5 lives gone", ov==1 && lv==0);

    printf("\n8) Speed curve (px/s, seconds to reach the hit zone ~%dpx):\n",SC_ZONE_X);
    int prev_ok=1; float last=0;
    int marks[]={0,5,10,25,50,75,100};
    for(unsigned m=0;m<sizeof(marks)/sizeof(marks[0]);m++){
        float sp=sc_speed(marks[m]); float secs=(float)SC_ZONE_X/sp;
        printf("     %3d hits -> %.0f px/s  (~%.2fs to zone)\n",marks[m],sp,secs);
        if(sp<last) prev_ok=0; last=sp;
    }
    ok("base brisk (<1.5s to zone) and non-decreasing", (float)SC_ZONE_X/sc_speed(0)<1.5f && prev_ok);

    printf("\n==== %d passed, %d failed ====\n", pass, fail);
    return fail?1:0;
}
