/* "What did they say?": the film goes back a few seconds and, when its subtitles are off, shows them for that stretch
   alone. Here: which subtitles to put on, and when the stretch is over. No drawing, no player */
#ifndef SB_SAID_H
#define SB_SAID_H
#define SAID_BACK 10.0
typedef struct { int ref; const char *lang; int forced, comm, pics, ext, sdh; } SaidSub; /* pics: pictures (they come slower); ext: a file to download */
/* the best one in the first wanted language that has any: every line of the talk (never a forced track while there is
   another), no commentary, words before pictures, the file's own before a downloaded one; -1 none */
int  said_pick(const SaidSub *l, int n, const char *const *want, int nw, int (*match)(const char *, const char *));
void said_begin(double t, double from);  /* on from now: asked at t, shown again from there */
int  said_on(void);
int  said_again(double t, double from);  /* asked once more while it is on: further back, the same end; 0: it was not on */
int  said_over(double t);                /* 1 once: past the place it was asked at, or gone elsewhere: take the subtitles away */
void said_drop(void);                    /* the viewer chose for themselves, or another film */
#endif
