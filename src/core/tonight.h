/* A night in a row: films and episodes put one after the other ("tonight", this profile's, on this TV), played by the
   player by itself, with the hour each starts and the one it all ends. A title seen leaves the list */
#ifndef SB_TONIGHT_H
#define SB_TONIGHT_H
#include "core/stremio.h"
#include <time.h>
#define TONIGHT_MAX 8
typedef struct NightItem_ { char type[16], id[SB_ID], vid[SB_VID], name[256], poster[512], bg[512], logo[512], se[32]; int min; } NightItem; /* vid "": a series whose episode is still being looked up; min 0: not known yet */
int  tonight_n(void);
int  tonight_at(int i, NightItem *o);
int  tonight_has(const char *id);                 /* any of that title in it */
int  tonight_add(const Item *it);                 /* a film, an episode, or a series (the episode they are at, the next one when that is in already): its place, -1 no room */
void tonight_remove(int i);
void tonight_move(int i, int to);
void tonight_seen(const char *id, const char *vid);
int  tonight_after(const char *id, const char *vid, NightItem *o); /* 1: that one is in the list, and this one comes after it */
int  tonight_tick(double now);                    /* while its card is up or one of it plays: episodes and lengths looked up; 1: something new is known */
int  tonight_minutes(int i);                      /* what is left of it, a usual length when not known */
time_t tonight_start(int i, time_t now);          /* when it starts, the first one starting now; i the number of them: when it all ends */
time_t tonight_end_after(const char *id, const char *vid, time_t now); /* the end, were the ones after that one to start now */
void tonight_hm(time_t t, char *o, size_t cap);
int  tonight_items(ItemList *out);                /* Home's row (itemlist_clear is the caller's) */
Item tonight_item(const NightItem *x);
#endif
