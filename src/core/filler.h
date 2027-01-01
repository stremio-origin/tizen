/* Anime without the filler: which episodes are not part of the story, from a small list made every week by the
   fork TeoVecioITA/tizen (tools/filler/build.mjs on its main branch, published on its branch "filler": AniFillerPedia's
   findings, https://anifillerpedia.wiki, CC BY-NC-SA 4.0), so nothing is asked of a service from the TV.
   An episode is known by its own number (kitsu:, mal:, anilist:) or, under an IMDb title, by its
   season or its place from the first one on; when the numbers do not add up nothing is said. Settings > Playback can go
   past them by themselves ("skipFiller", off). Main thread */
#ifndef SB_FILLER_H
#define SB_FILLER_H
#include "cJSON.h"
void     filler_ask(void);               /* the list, a day old at most; an older one meanwhile */
unsigned filler_version(void);           /* goes up when the list comes */
int      filler_take(const char *json);  /* 1: a good one, in use from now */
int      filler_is(const char *vid, const cJSON *videos);   /* videos: the series' episodes, as its page has them */
int      filler_skip_on(void);
/* the episode after this one that is part of the story, NULL none; skipped: how many were gone past */
const cJSON *filler_next(const char *vid, const cJSON *videos, int *skipped);
#endif
