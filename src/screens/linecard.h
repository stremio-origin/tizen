/* "Line by line", over the film while it plays: the line being said, Left the one just missed, Right the next one.
   What goes where: core/linestep.h */
#ifndef SB_LINECARD_H
#define SB_LINECARD_H
enum { LINECARD_WAIT = 0 /* the subtitles on their way */, LINECARD_READY, LINECARD_NO /* none to go through */ };
void linecard_open(void);
void linecard_show(int what, const char *line, int at, int n); /* at of n (from 0), -1 before the first */
void linecard_end(int k);                                  /* nothing that way: a nudge */
void linecard_close(void);
int  linecard_on(void);
int  linecard_ptr(float x, float y, int down);             /* -1 / 1: its two sides pressed; 0 */
void linecard_tick(float dt);
void linecard_draw(void);
#endif
