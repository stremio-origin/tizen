/* The streams list, narrowed: clean sources (core/srcfilter.h reads what each one says of itself) and the person's own
   choices, kept for the next title: only their audio language, one quality, a largest size */
#ifndef SB_SRCSIFT_H
#define SB_SRCSIFT_H
#include "core/stremio.h"
typedef struct { int clean, lang, res, gb; } Sift; /* clean 1 (the default) / 0; lang 1: only the person's language; res 0 any, 2160, 1080; gb 0 any, else the most */
enum { SIFT_IN, SIFT_JUNK, SIFT_EPISODE, SIFT_TITLE, SIFT_CAM }; /* why clean sources leave one out */
Sift        sift_get(void);
void        sift_set(const Sift *s);
void        sift_turn(Sift *s, int which);        /* the next choice of: 0 language, 1 quality, 2 size, 3 clean */
const char *sift_lang(void);                      /* the person's audio language (else the app's): "ita" */
/* one addon's answer judged together: why[i] for each (an addon whose every source reads the same odd way is believed) */
void        sift_judge(const Stream *l, int n, const char *type, const char *vid, unsigned char *why);
int         sift_shows(const Sift *s, const Stream *x, int why); /* 1: in the list */
int         sift_clean(StreamGroup *g, const char *type, const char *vid); /* for the choices made without the list: what is not clean taken out (the setting on); how many */
#endif
