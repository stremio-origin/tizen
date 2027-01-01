/* "Random episode": a card over a series' page with one of its aired episodes drawn by lot; play it, draw another, or
   keep to the ones already watched (a sitcom seen a hundred times). An episode not watched yet keeps its plot and its
   picture to itself when the spoilers setting says so */
#ifndef SB_EPCARD_H
#define SB_EPCARD_H
#include "core/app.h"
#include "core/stremio.h"
typedef struct { char vid[SB_VID], name[160], plot[420], still[300]; int s, e, watched; } EpCand;
int  ep_draw(const EpCand *l, int n, int seen, int last, unsigned r); /* one of them (seen: among the watched), never last again while there is another; -1 none */
void epcard_open(const char *seriesId, EpCand *l, int n, void (*play)(const char *vid)); /* l: malloc'd, the card's from now */
extern Screen epScreen;
#endif
