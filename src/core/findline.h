/* "Find a line": what somebody says in the film, by a few words of it. The subtitles' lines kept without capitals, accents
   or punctuation; a line answers with all the words (each the beginning of one of its own), best the words one after the
   other, and a sentence running over two lines counts as one. No drawing, no player */
#ifndef SB_FINDLINE_H
#define SB_FINDLINE_H
#include <stddef.h>
#include "core/subs.h"
#define FIND_HITS 60
typedef struct { double t; int at, two, score; } FindHit;   /* t: when it is said; two: it runs into the next line */
typedef struct { int n; double *s; char **raw, **fold; } FindText;
void find_take(FindText *f, const Cue *c, int n);           /* its own copy, in the order they are said */
void find_drop(FindText *f);
int  find_query(const FindText *f, const char *q, FindHit *out, int max); /* the best first, then as they are said; 0 under two letters */
void find_show(const FindText *f, const FindHit *h, char *out, size_t cap); /* its words in one line, without tags */
void find_fold(const char *in, char *out, size_t cap);      /* " words like this " */
#endif
