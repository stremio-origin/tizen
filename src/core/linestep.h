/* Going through a film line by line: the subtitles' lines in the order they are said, without what is not said (a noise
   between brackets, a note of music), and which one a press goes to. No drawing, no player */
#ifndef SB_LINESTEP_H
#define SB_LINESTEP_H
#include "core/subs.h"
#define STEP_LEAD 0.35   /* the film starts this long before the line */
#define STEP_AGAIN 1.5   /* back, this long into a line: its beginning; sooner, the one before */
typedef struct { double s, e; char *t; } StepLine;
typedef struct { int n; StepLine *l; } StepText;
void step_take(StepText *x, const Cue *c, int n);  /* its own copy */
void step_drop(StepText *x);
int  step_at(const StepText *x, double t);         /* the last one begun at t, -1 none yet */
int  step_go(const StepText *x, double t, int held, int dir); /* the one to go to: dir -1 or 1; held: the one the last press chose, just now (-1 none); -1 nowhere */
#endif
