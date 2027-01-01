/* Kids profiles: a profile marked Kids (Who's watching > Manage profiles) sees only titles for children.
   - In the lists (Home's and Discover's rows, Search, Similar, For you): only titles whose genres say they are for
     children (Animation, Family, Kids; in the languages the addons answer in) and none that say otherwise (Horror,
     Thriller, Crime, War...). A title whose genres are not known is left out: the lists ask, they never guess.
   - At Play: the official rating, else the age IMDb's Parents Guide comes to (its "severe" always counts), above
     KIDS_MAX_AGE stops the film. An age not known lets it play: the lists have chosen already.
   - Turning Kids off asks main's code when main is locked (a child cannot undo it alone), and so do
     leaving it for a profile that is not Kids, making a new one and every editor.
   Main is never a Kids profile: it is the account's own. Logs carry counts, never a title. */
#ifndef SB_KIDS_H
#define SB_KIDS_H
#include "cJSON.h"
#include "core/stremio.h"
#include "core/parental.h"

#define KIDS_MAX_AGE 12   /* the oldest age a Kids profile plays (13+, PG-13 and up: stopped) */
enum { KG_UNKNOWN = 0, KG_KIDS = 1, KG_NOT = 2 };

int kids_on(void);                                        /* the profile in use is a Kids profile */
int kids_class_meta(const cJSON *m);                      /* a meta's genres ("genres", "genre", links of category Genres): KG_* */
int kids_class_tmdb(const unsigned short *gen, int n);    /* TMDB's genre ids: KG_* */
int kids_filter_list(ItemList *l);                        /* on a Kids profile: only KG_KIDS kept (in order); how many taken out */
int kids_age_of_guide(const ParGuide *g);                 /* the Parents Guide as an age (as the viewer notice reads it); -1 nothing to say */
int kids_age_ok(int age);                                 /* -1 (not known) or up to KIDS_MAX_AGE */
int kids_age_of(int rating, int guide);                    /* the two sources as one age (-1: that one says nothing) */
#endif
