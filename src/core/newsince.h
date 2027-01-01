/* What came out while the person was away: Home's row "New while you were away". For the Library's series (as
   core/notify.h chooses them): the episodes out since they last used the app and not watched yet, a card a series, the
   newest first. A visit ends when the app is left for AWAY_GAP s: until then the row stays as it was found, and it
   always reaches SINCE_MIN days back (someone here every evening still finds yesterday's). The dates: the new-episodes
   catalogs' (core/notify.c) and, for a series they do not know (an anime under its own number), the Calendar's, asked a
   moment after the start. Main thread */
#ifndef SB_NEWSINCE_H
#define SB_NEWSINCE_H
#include "core/stremio.h"
#define AWAY_GAP (4 * 3600.0)
#define SINCE_MIN 3    /* days */
#define SINCE_MAX 60
void   since_tick(void (*changed)(void));   /* once a frame */
double since_when(double now);              /* episodes out after this are news */
int    since_items(ItemList *out);          /* 0 nothing */
void   since_dismiss(const Item *it);       /* this series out of the row until a newer episode comes out */
#endif
