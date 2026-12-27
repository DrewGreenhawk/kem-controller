/* Lights Out core -- 2 columns x 7 rows (the 14 side buttons).
 * Each cell is 0 (red) or 1 (green). A press flips itself and its
 * up/down/left(across) neighbors. Start all red, win when all green.
 * Shared by the device game and the host test. */
#ifndef LIGHTSOUT_CORE_H
#define LIGHTSOUT_CORE_H
#include <stdlib.h>
#define LO_ROWS 7
#define LO_COLS 2
#define LO_N    (LO_ROWS*LO_COLS)           /* 14 */
typedef struct { unsigned char st[LO_N]; } LoBoard;
/* index i -> col=i/LO_ROWS, row=i%LO_ROWS  (col0=0..6 fb0, col1=7..13 fb1) */
static void lo_reset_green(LoBoard*b){ for(int i=0;i<LO_N;i++) b->st[i]=1; }  /* solved */
static void lo_press(LoBoard*b,int i){
    if(i<0||i>=LO_N)return;
    int col=i/LO_ROWS, row=i%LO_ROWS;
    b->st[i]^=1;
    if(row>0)          b->st[i-1]^=1;        /* up   */
    if(row<LO_ROWS-1)  b->st[i+1]^=1;        /* down */
    if(col==0)         b->st[i+LO_ROWS]^=1;  /* across -> col1 */
    else               b->st[i-LO_ROWS]^=1;  /* across -> col0 */
}
static int lo_won(const LoBoard*b){ for(int i=0;i<LO_N;i++) if(!b->st[i])return 0; return 1; }
/* scramble from solved by `moves` random presses -> provably always solvable */
static void lo_scramble(LoBoard*b,int moves){
    int guard=0;
    do { lo_reset_green(b); for(int m=0;m<moves;m++) lo_press(b, rand()%LO_N); }
    while(lo_won(b) && ++guard<30);          /* don't hand back an already-solved board */
}
#endif
