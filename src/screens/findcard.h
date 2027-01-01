/* "Find a line", over the paused film: the letters on one side, what answers on the other as it is typed, each with the
   moment it is said; OK goes there. What searches: core/findline.h */
#ifndef SB_FINDCARD_H
#define SB_FINDCARD_H
#include "core/subs.h"
enum { FINDCARD_NONE = 0, FINDCARD_CLOSE, FINDCARD_GO };
enum { FINDT_WAIT = 0 /* the subtitles on their way */, FINDT_ALL, FINDT_PART /* only what was loaded so far */, FINDT_NO /* none to search */ };
void   findcard_open(void);
void   findcard_text(const Cue *c, int n, int what);   /* its own copy; what was typed is looked for again */
int    findcard_what(void);
void   findcard_close(void);
int    findcard_on(void);
int    findcard_key(int k);                             /* as the remote sends it (not mirrored) FINDCARD_* */
int    findcard_ptr(float x, float y, int down);
double findcard_at(void);                               /* the moment chosen, on the subtitles' clock */
void   findcard_tick(float dt);
void   findcard_draw(void);
#endif
