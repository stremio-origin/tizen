/* A Kids profile's time of the day: how many minutes of film it may play in a day, set beside "Kids profile" in its editor.
   Only what plays counts, not the browsing; at midnight it starts again. More of it is given for the day with the main
   profile's code. Kept by the account's own store ("kidsTime"), out of the child's reach. No drawing */
#ifndef SB_KIDSTIME_H
#define SB_KIDSTIME_H
#include <time.h>
#define KT_WARN 300       /* s left: it is said */
#define KT_MORE 30        /* minutes a code gives */
int    kidstime_limit(const char *id);               /* minutes, 0 none */
void   kidstime_set(const char *id, int minutes);
int    kidstime_step(int minutes);                   /* the next of the choices: none, 30, 45, 60, 90, 120, 180 */
double kidstime_left(const char *id, time_t now);    /* s, -1 no limit */
void   kidstime_add(const char *id, time_t now, double secs);
void   kidstime_more(const char *id, time_t now, int minutes);
#endif
