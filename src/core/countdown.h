/* How long until something comes out. An addon gives a date ("2026-12-04T00:00:00.000Z": the day is all it knows, and the
   day it says is the one meant) or a moment ("2026-12-04T02:00:00.000Z": counted down to the minute, on the TV's own
   clock and day). No state, no drawing. */
#ifndef SB_COUNTDOWN_H
#define SB_COUNTDOWN_H
#include <stddef.h>
enum { AIR_NONE = 0, AIR_DAY = 1, AIR_AT = 2 };
int  air_time(const char *iso, double *at);               /* the text of a date read: what it is, and when (s) */
int  air_ymd(double at, int kind);                        /* the day it falls on: 20261204 */
int  air_days(double at, int kind, double now);           /* days from the TV's today to that day (0 today, negative past) */
int  air_coming(double at, int kind, double now);         /* not out yet (a day: until it is over) */
void air_in(double at, int kind, double now, int secs, char *out, size_t cap); /* "In 2 d 5 h", "In 3 h 20 min", "Tomorrow"; secs: the last hour with its seconds; "" once out */
#endif
