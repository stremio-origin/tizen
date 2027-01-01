/* The offer of another source while one keeps stopping (core/slowsrc.h): a card in the corner, the film going on beside
   it; what the other source is, and the answer. Nobody there: it goes away by itself after SLOWCARD_WAIT s, nothing
   changed. */
#ifndef SB_SLOWCARD_H
#define SB_SLOWCARD_H
#define SLOWCARD_WAIT 25.0
enum { SLOWCARD_NONE = 0, SLOWCARD_YES, SLOWCARD_NO, SLOWCARD_LATER };
void slowcard_open(const char *facts, const char *meta, double now);
void slowcard_close(void);
int  slowcard_on(void);
int  slowcard_key(int k, double now);       /* (already mirrored right to left) SLOWCARD_* */
int  slowcard_ptr(float x, float y, int down);
int  slowcard_tick(float dt, double now);
void slowcard_draw(void);
#endif
