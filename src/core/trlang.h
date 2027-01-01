/* A trailer's language: the choices in Settings as an ordered list, and the parts of finding one in that language that
   need neither the network nor the TV (tests/trailerlang runs them on their own). */
#ifndef SB_TRLANG_H
#define SB_TRLANG_H
#include <stddef.h>
#define TRL_MAX 3
#define TRL_ORIG "orig"   /* the trailer as the film has it: what the app always picked */
typedef struct { const char *code, *tag, *store; } TrlLang; /* the settings' code ("ita"), its language tag ("it"), the country whose store speaks it ("it", "" none) */
const TrlLang *trl_lang(const char *codeOrTag);              /* NULL: not one of them */
/* the choices in order, as tags ("it", "en") or TRL_ORIG, no doubles; uiLang stands in for "auto" (an English app: TRL_ORIG,
   as it always was). "" and "none" are skipped, and nothing after TRL_ORIG counts. Returns how many (0: TRL_ORIG alone, nothing to look for) */
int trl_choices(const char *uiLang, const char *a, const char *b, const char *c, char out[TRL_MAX][8]);
const char *trl_tag(const char *tag);                        /* a clip's own tag as one of ours ("it-IT" -> "it"), "" when it is none of them */
/* the languages one title's trailer is worth looking for in, for the viewer to change to: the choices of Settings, then the title's own (orig, "" not known), then English; no doubles */
#define TRL_ALT (TRL_MAX + 2)
int trl_alts(char want[][8], int nwant, const char *orig, char out[TRL_ALT][8]);
int trl_match(const char *tag, const char *want);            /* "it-IT" for "it": 0 no, 1 the language, 2 the region's own too */
/* the first trailer's playlist on a title's public Apple TV page (its Trailers shelf; never an extra or the header's clip) */
int trl_page_trailer(const char *html, char *out, size_t cap);
/* a title's page in a list made every week (tools/trailer-pages), in 1024 files: under its IMDb id when that is known, and under its names.
   trl_key: a name as the list has it ("Fast & Furious" -> "fastfurious", "L'Odyssée" -> "lodyssee"); trl_list_file: which file it is in ("1a7") */
void trl_key(const char *name, char *out, size_t cap);
void trl_list_file(const char *key, char out[8]);
int trl_list_find(const char *list, const char *key, int show, const char *store, char out[][64], int max); /* the pages of that name in that country, how many */
int trl_list_orig(const char *list, const char *imdb, char out[8]); /* the language it was made in, when the list says one ("tt0245429 o ja"; none for one made in English) */
int trl_page_is(const char *html, int year, const char *directors); /* many share a name: a page of that year (one off at most), and by one of them ("A,B") when both say who made it (then two off at most) */
/* a playlist with one picture and its sound in that language, out of a master playlist: the sound is a list of its own there,
   and the TV starts on the first picture it is given, so it is given the one worth playing. maxW, maxBps: no larger picture, no
   heavier where there is a lighter one. 1 made; 0 no sound in that language (or nothing this app plays); -1 protected: left alone */
int trl_playlist(const char *master, const char *want, int maxW, double maxBps, char *out, size_t cap);
#endif
