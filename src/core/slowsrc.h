/* A source that can't keep up, told from a passing hiccup: how often and how long the film stopped to load in the last
   minutes, the loading that follows a jump left out. When it adds up the line is tried first (SLOW_LINE): if that is what
   is slow no source would help and nothing is said for a while; if it answers, the source is to blame (SLOW_FIND: another
   one is looked for and offered, never taken without a yes). No drawing, no network */
#ifndef SB_SLOWSRC_H
#define SB_SLOWSRC_H
#define SLOW_WINDOW 300.0
#define SLOW_MAX 3   /* offers for one film at most */
enum { SLOW_NONE = 0, SLOW_LINE, SLOW_FIND };
void slow_film(void);                   /* another film or episode */
void slow_source(double now);           /* the same film from another source: from zero */
void slow_seek(double now);             /* a jump */
int  slow_tick(int loading, double now);
void slow_line(int ok, double now);     /* the line's answer to SLOW_LINE */
void slow_quiet(double secs, double now); /* none found, no answer, no thanks (secs 0: not for this film any more) */
int  slow_count(void);                  /* the stops counted */
int  slow_fits(double cur, double cand, double secs, double mbps); /* would a file of cand bytes ask less of the line than cur? secs: its length, mbps: the line, 0 not known */
#endif
