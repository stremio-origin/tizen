/* "Your year": what this profile watched, as the app saw it played: the time, month by month, films and episodes seen to
   the end, series finished, the genres, the people and the titles it went to. It starts the day the app can keep it:
   nothing from before is made up. Kept on this TV ("yearLog"), a year at a time, the last three. No drawing */
#ifndef SB_YEARLOG_H
#define SB_YEARLOG_H
#include <time.h>
#include "cJSON.h"
typedef struct { char name[96]; double s; } YearTop;
typedef struct { int year, films, eps, series, titles, ng, na, nt; double secs, month[12]; YearTop g[4], a[5], t[3]; time_t from; } YearSum; /* from: the first thing kept */
void yearlog_watch(const char *id, const char *name, const cJSON *meta, time_t now, double secs); /* so much of it played */
void yearlog_done(int film, time_t now);                 /* a film or an episode seen to its end */
void yearlog_series(const char *id, time_t now);         /* the last episode of a series that is over (once each) */
int  yearlog_sum(int year, YearSum *o);                  /* 0 nothing kept of it */
#endif
