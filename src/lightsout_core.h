/* Lights Out core -- 2 columns x 7 rows (the 14 side buttons).
 * Each cell holds 0..ncol-1. A press steps itself and its up/down/across
 * neighbors one color forward (mod ncol). Solved = every cell at the top
 * color (green). ncol=2 is easy (red<->green); ncol=3 is hard
 * (red->amber->green->red, so some buttons must be pressed twice).
 * Scrambled from a solved board, so it's provably always solvable.
 * Shared by the device game and the host test. */
#ifndef LIGHTSOUT_CORE_H
#define LIGHTSOUT_CORE_H
#include <stdlib.h>
#define LO_ROWS 7
#define LO_COLS 2
#define LO_N    (LO_ROWS*LO_COLS)           /* 14 */
typedef struct { unsigned char st[LO_N]; int ncol; } LoBoard;
/* index i -> col=i/LO_ROWS, row=i%LO_ROWS  (col0=0..6 fb0, col1=7..13 fb1) */
static void lo_reset(LoBoard*b,int ncol){
    b->ncol = (ncol<2)?2:ncol;
    for(int i=0;i<LO_N;i++) b->st[i]=(unsigned char)(b->ncol-1);   /* solved = all green */
}
static void lo_reset_green(LoBoard*b){ lo_reset(b,2); }            /* back-compat: 2-color */
static void lo_step(LoBoard*b,int i){ b->st[i]=(unsigned char)((b->st[i]+1)%b->ncol); }
static void lo_press(LoBoard*b,int i){
    if(i<0||i>=LO_N)return;
    int col=i/LO_ROWS, row=i%LO_ROWS;
    lo_step(b,i);
    if(row>0)          lo_step(b,i-1);        /* up   */
    if(row<LO_ROWS-1)  lo_step(b,i+1);        /* down */
    if(col==0)         lo_step(b,i+LO_ROWS);  /* across -> col1 */
    else               lo_step(b,i-LO_ROWS);  /* across -> col0 */
}
static int lo_won(const LoBoard*b){ int g=b->ncol-1; for(int i=0;i<LO_N;i++) if(b->st[i]!=g)return 0; return 1; }
/* scramble from solved by `moves` random presses -> provably always solvable.
 * keeps the board's current ncol (set it with lo_reset first). */
static void lo_scramble(LoBoard*b,int moves){
    int ncol=(b->ncol<2)?2:b->ncol, guard=0;
    do { lo_reset(b,ncol); for(int m=0;m<moves;m++) lo_press(b, rand()%LO_N); }
    while(lo_won(b) && ++guard<30);          /* don't hand back an already-solved board */
}
#endif
