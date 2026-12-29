#include <stdio.h>
#include <string.h>
#include "lightsout_core.h"
static int pass=0,fail=0;
static void ok(const char*n,int c){printf("  [%s] %s\n",c?"PASS":"FAIL",n);if(c)pass++;else fail++;}
int main(void){
    LoBoard b;
    printf("Lights Out logic test (%d cols x %d rows = %d cells)\n",LO_COLS,LO_ROWS,LO_N);

    printf("\n1) A press flips exactly self + up/down/across:\n");
    lo_reset_green(&b);                      /* all green(1) */
    lo_press(&b, 0);                         /* col0,row0: self, down(1), across(7) */
    int want_off[]={0,1,7}; int okc=1;
    for(int i=0;i<LO_N;i++){int should=0;for(unsigned k=0;k<sizeof(want_off)/sizeof(int);k++)if(want_off[k]==i)should=1;
        if(b.st[i]!=(should?0:1))okc=0;}
    ok("corner press toggles self, down, and across only", okc);
    lo_reset_green(&b);
    lo_press(&b,8);                          /* col1,row1: self8, up7, down9, across1 */
    int w2[]={1,7,8,9}; okc=1;
    for(int i=0;i<LO_N;i++){int should=0;for(unsigned k=0;k<sizeof(w2)/sizeof(int);k++)if(w2[k]==i)should=1;
        if(b.st[i]!=(should?0:1))okc=0;}
    ok("middle press toggles self, up, down, across", okc);

    printf("\n2) A press is its own inverse (press twice = no change):\n");
    lo_scramble(&b,17); LoBoard c=b;
    for(int i=0;i<LO_N;i++){ lo_press(&b,i); lo_press(&b,i); }
    ok("double-pressing every cell returns the exact board", memcmp(b.st,c.st,LO_N)==0);

    printf("\n3) Scramble is ALWAYS solvable (replay the scramble sequence solves it):\n");
    int solvable=1, nontrivial=1;
    srand(12345);
    for(int t=0;t<20000;t++){
        int moves=1+rand()%25; int seq[64]; int k=moves; if(k>64)k=64;
        lo_reset_green(&b);
        for(int m=0;m<k;m++){ seq[m]=rand()%LO_N; lo_press(&b,seq[m]); }
        if(lo_won(&b)) continue;             /* rare: scramble canceled out, skip */
        /* a valid solution: press the same sequence again (each press involutive) */
        for(int m=0;m<k;m++) lo_press(&b,seq[m]);
        if(!lo_won(&b)) solvable=0;
    }
    ok("20000 random scrambles all solvable", solvable);

    printf("\n4) Win detection:\n");
    lo_reset_green(&b); ok("all green = won", lo_won(&b));
    b.st[5]=0; ok("one red = not won", !lo_won(&b));
    lo_scramble(&b,12); ok("a fresh scramble is not already solved", !lo_won(&b));

    printf("\n5) Scramble difficulty scales (more moves -> more red on average):\n");
    srand(7); int easy=0,hard=0;
    for(int t=0;t<400;t++){ lo_scramble(&b,4); for(int i=0;i<LO_N;i++)easy+=!b.st[i];
                            lo_scramble(&b,40); for(int i=0;i<LO_N;i++)hard+=!b.st[i]; }
    printf("     avg red: easy(4 moves)=%.1f  hard(40 moves)=%.1f\n",easy/400.0,hard/400.0);
    ok("harder scramble leaves more cells red", hard>easy);

    printf("\n6) Hard mode (3 colors: red->amber->green) is always solvable:\n");
    int hsolv=1; srand(999);
    for(int t=0;t<20000;t++){
        int moves=1+rand()%25; int seq[64]; int k=moves; if(k>64)k=64;
        lo_reset(&b,3);
        for(int m=0;m<k;m++){ seq[m]=rand()%LO_N; lo_press(&b,seq[m]); }
        if(lo_won(&b)) continue;
        /* each press cycles +1 of 3, so applying the scramble 2 more times = identity -> solved */
        for(int rep=0;rep<2;rep++) for(int m=0;m<k;m++) lo_press(&b,seq[m]);
        if(!lo_won(&b)) hsolv=0;
    }
    ok("20000 hard-mode scrambles all solvable", hsolv);
    lo_reset(&b,3); ok("hard: all green = won", lo_won(&b));
    lo_press(&b,3); ok("hard: one press leaves it unsolved", !lo_won(&b));
    { lo_reset(&b,3); int v0=b.st[3]; lo_press(&b,3); lo_press(&b,3); lo_press(&b,3);
      ok("hard: pressing one cell 3x returns it (red->amber->green->red)", b.st[3]==v0); }

    printf("\n==== %d passed, %d failed ====\n",pass,fail);
    return fail?1:0;
}
