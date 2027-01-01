/* Settings > Playback and > Appearance: Hide what you have watched ("hideWatched", off until turned on). What carries the watched check
   leaves the rows that suggest things (Home's catalogs, Discover and its spotlight); Continue Watching, the Library,
   Search and a title's page are never touched */
#ifndef SB_HIDEWATCHED_H
#define SB_HIDEWATCHED_H
#include "core/stremio.h"
int hide_watched_on(void);
int hide_watched(ItemList *l);  /* how many left it (a series seen to the end whose page is not here yet: at the next hide_tick) */
int hide_row(ItemList *l);      /* for such a row: "Not for me" (core/taste.h), then these */
void hide_tick(double now, void (*changed)(void)); /* every frame: asks for the pages it waits for; changed: the rows are to be made again */
#endif
