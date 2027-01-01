/* Subtitles in a second language, at the top of the picture while the usual ones stay at the bottom: a text track of the
   file or a downloaded one. This part keeps the choice and says which lines show; the player lists the tracks and draws
   the lines. The language chosen is kept (the setting "sub2Lang", "" none) and looked for in every film after */
#ifndef SB_SUB2_H
#define SB_SUB2_H
#include "core/mkvsubs.h"
#include <stddef.h>
enum { SUB2_OFF = 0, SUB2_EMB, SUB2_EXT };
void sub2_reset(void);                                   /* another film: nothing on */
void sub2_off(void);
void sub2_emb(int n, const char *lang);                  /* the file's nth subtitle track */
void sub2_ext(const char *url, const char *lang, void (*failed)(void)); /* a downloaded one; failed(): it could not be read, off again */
int  sub2_kind(void);
int  sub2_is_emb(int n); int sub2_is_url(const char *url);
const char *sub2_lang(void);
int  sub2_loading(void);
/* the lines at a time (each kind on its own clock: the viewer's delay belongs to one file): how many (4 at most), in buf;
   signs the file puts somewhere on the picture are left out, only what is spoken shows twice */
int  sub2_lines(MkvSession *m, double tEmb, double tExt, char *buf, size_t cap, char **lp, int max);
#endif
