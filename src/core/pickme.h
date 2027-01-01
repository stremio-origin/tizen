/* "Pick for me": one title for tonight. From what is asked (film or series, the time there is, a genre) a title out of
   the installed catalogs that this person has never started, one at a time.
   - Where from: the genres' folders of Discover (core/folders.h) and, for Cinemeta, its best rated beside its most
     seen; with no genre asked, four genres taken at random, and the For you picks. Each catalog is read page after
     page until PICK_ENOUGH titles answer what was asked (a catalog's first page alone often has none of 90 minutes).
   - What is left out: anything ever played or marked watched, "Not for me", what is not out yet,
     titles rated under 6 (while there are others), and those proposed already since the app started.
   - The time: a film's length, a series' episode; titles that fill it come out more often than much shorter ones. Most
     catalogs tell it; for the others the title's page is asked, one title at a time, PICK_TRIES at most.
   Main thread only, never blocks. Logs carry counts, never a title. */
#ifndef SB_PICKME_H
#define SB_PICKME_H
#include "core/stremio.h"
#define PICK_TRIES 16
#define PICK_ENOUGH 80
enum { PICK_ANY = 0, PICK_FILM, PICK_SERIES };
enum { PICK_IDLE = 0, PICK_LOOKING, PICK_FOUND, PICK_NONE };
typedef struct { int type, minutes; char genre[96], who[40]; } PickAsk; /* minutes 0: no limit; genre: a folder's name, "" any; who: the other profile it is for too, "" nobody (core/twoseen.h) */
void pick_start(const PickAsk *a);     /* asks the catalogs */
void pick_next(void);                  /* another one, from the same (reading on when few are left) */
void pick_stop(void);                  /* let go: what is on its way is ignored */
void pick_tick(double now);
int  pick_state(void);
const Item *pick_item(int *minutes);   /* the one found (minutes 0: not told) */
int  pick_genres(char (*out)[96], int max); /* the genres that can be asked */
int  pick_fits(int series, int runtime, int limit);
#endif
