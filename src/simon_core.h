/* Simon core -- watch a growing sequence of lit pads, repeat it back.
 * Pads = the 14 side buttons. Each round appends one random pad; the player
 * must reproduce the whole sequence in order. One wrong press ends the game. */
#ifndef SIMON_CORE_H
#define SIMON_CORE_H
#include <stdlib.h>
#define SIM_MAXLEN 128
#define SIM_PADS   14
typedef struct { unsigned char seq[SIM_MAXLEN]; int len; int pos; } SimGame;
static void sim_new(SimGame*g){ g->len=0; g->pos=0; }
static void sim_add(SimGame*g){ if(g->len<SIM_MAXLEN) g->seq[g->len++]=(unsigned char)(rand()%SIM_PADS); g->pos=0; }
/* feed a pad the player pressed. -1 wrong (game over), 1 correct-continue, 2 sequence complete */
static int sim_input(SimGame*g,int pad){
    if(g->pos>=g->len) return 0;
    if(g->seq[g->pos]!=pad) return -1;
    g->pos++;
    return (g->pos==g->len) ? 2 : 1;
}
#endif
