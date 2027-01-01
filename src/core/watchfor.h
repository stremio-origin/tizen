/* "Tell me when it can be watched": a film still in cinemas, asked for from its card's menu. Now and then, with the app
   open and nobody using it, its sources are asked of the installed addons; once there are some made from a disc or a
   stream (never a recording in a cinema) it is said, and the film waits in a row on Home until it is watched. Kept for
   this profile ("watchFor"). Nothing runs while the app is closed. Main thread */
#ifndef SB_WATCHFOR_H
#define SB_WATCHFOR_H
#include "core/stremio.h"
#define WATCHFOR_MAX 30
#define WATCHFOR_EVERY (6 * 3600.0)
#define WATCHFOR_NEED 2     /* as many good sources: one alone is often a fake */
int  watchfor_offer(const Item *it);          /* worth asking: a film of this year, the last or one to come, not watched */
int  watchfor_has(const char *id);
int  watchfor_toggle(const Item *it);         /* 1 waited for from now, 0 no longer, -1 too many */
int  watchfor_good(const Stream *s);          /* a source worth telling about */
int  watchfor_items(ItemList *out);           /* the ones that can be watched now, the latest first */
void watchfor_tick(double now, int quiet, void (*changed)(void), void (*tell)(const Item *film)); /* now: seconds of the clock on the wall; quiet: nobody is using it */
#endif
