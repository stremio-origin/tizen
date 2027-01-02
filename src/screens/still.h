/* "Are you still watching?": episodes that start by themselves stop after a few with nobody touching the remote, so who
   fell asleep finds their place where it was. The count is of episodes finished since the last key (or a command from
   the phone); at the limit (Settings > Playback, "stillAsk") the next one starts all the same and is held at its first
   picture with the question over it: Continue only lets it play. No answer for STILL_WAIT s: the player closes, that
   episode stays first in Continue Watching */
#ifndef SB_STILL_H
#define SB_STILL_H
#define STILL_DEF "3"
#define STILL_WAIT 600.0
enum { STILL_NONE = 0, STILL_GO, STILL_STOP };
int  still_limit(void);                          /* episodes in a row before it asks; 0 never */
int  still_ask(double now, double lastInput);    /* the next episode is about to start by itself: 1 = ask as it begins */
void still_open(const char *name, const char *ep, double now); /* the show, and the episode held ("S1 E4") */
void still_close(void);
int  still_on(void);
int  still_key(int k);                           /* (already mirrored right to left) STILL_* */
int  still_ptr(float x, float y, int down);      /* STILL_* */
int  still_tick(float dt, double now);           /* STILL_STOP once nobody answered */
void still_draw(void);
#endif
