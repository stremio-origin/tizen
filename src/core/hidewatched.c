#include "core/hidewatched.h"
#include "core/json.h"
#include "core/store.h"
#include "core/taste.h"
#include "core/traktwatch.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
int hide_watched_on(void) { return !strcmp(store_get("hideWatched", "false"), "true"); }
/* A series is watched when every episode that is out is, and only its page lists them: a row comes before any page does,
   and a series seen to the end stayed in it. The page of each series begun is asked for (two at a time), what it says
   kept under the marks it was said for, and the rows made again once if some are to go. */
typedef struct { char id[SB_ID]; unsigned sig, gen; unsigned char st, done; double at; } Show; /* st: 0 to ask, 1 asked, 2 known; done: seen to the end */
#define SHOWS 96
#define AGAIN 21600 /* (asked again: an episode may have come out) */
static Show sh[SHOWS]; static int shN, found, todo;
static unsigned marks(const char *id) { const cJSON *s = js_obj(lib_get(id), "state"), *e; const char *w = js_str(s, "watched", ""); const cJSON *we = js_arr(s, "watchedEpisodes"); unsigned h = 2166136261u; int any = *w || tw_show_known(id);
  for (; *w; w++) h = (h ^ (unsigned char)*w) * 16777619u; if (we) cJSON_ArrayForEach(e, we) { any = 1; h = (h ^ 7u) * 16777619u; } h = (h ^ tw_ver()) * 16777619u; return any ? h | 1u : 0; }
static int seen_through(const Item *it) {
  unsigned sig = marks(it->id); if (!sig || sb_meta_cached(it->type, it->id)) return 0; /* (never begun; or its page is here, and lib_item_watched has answered) */
  int k = 0; while (k < shN && strcmp(sh[k].id, it->id)) k++;
  if (k == shN) { if (shN >= SHOWS) return 0; /* (full: that one stays, as before; a place taken from another would have both asked again, and the rows made again, for ever) */ shN++; memset(&sh[k], 0, sizeof sh[k]); sh[k].gen = 1; snprintf(sh[k].id, sizeof sh[k].id, "%s", it->id); sh[k].sig = sig; todo = 1; return 0; }
  if (sh[k].sig != sig) { sh[k].sig = sig; sh[k].st = sh[k].done = 0; sh[k].gen++; todo = 1; } return sh[k].done; }
int hide_watched(ItemList *l) {
  if (!l || !l->n || !hide_watched_on()) return 0; int k = 0, out = 0;
  for (int i = 0; i < l->n; i++) { const Item *it = &l->items[i]; int se = !strcmp(it->type, "series"); if ((se || !strcmp(it->type, "movie")) && (lib_item_watched(it) || (se && seen_through(it)))) { out++; continue; } if (k != i) l->items[k] = l->items[i]; k++; }
  l->n = k; return out; }
int hide_row(ItemList *l) { int n = taste_hide_list(l); return n + hide_watched(l); }
static void on_show(cJSON *m, void *ud) { unsigned long long t = (unsigned long long)(uintptr_t)ud; Show *s = &sh[t & 127]; if ((t & 127) >= SHOWS || (s->gen & 0xffffff) != (t >> 7) || s->st != 1) return; s->st = 2; if (!m) return; /* (no answer: as it was) */
  int d = lib_series_watched(lib_get(s->id), js_arr(m, "videos")); if (d && !s->done) found = 1; s->done = (unsigned char)d; }
void hide_tick(double now, void (*changed)(void)) {
  static double at; if (now >= at && now - at < 0.2) return; at = now; if (!todo || !hide_watched_on()) return; int out = 0, left = 0;
  for (int i = 0; i < shN; i++) { Show *s = &sh[i]; if (s->st == 1 && now - s->at > 20) s->st = 2; /* (it never came) */ if (s->st == 2 && s->done && now - s->at > AGAIN) { s->st = 0; s->gen++; } out += s->st == 1; }
  for (int i = 0; i < shN; i++) { Show *s = &sh[i]; if (s->st) continue; if (out >= 2) { left = 1; break; } out++; s->st = 1; s->at = now; sb_meta("series", s->id, on_show, (void *)(uintptr_t)(((unsigned long long)(s->gen & 0xffffff) << 7) | (unsigned)i)); }
  for (int i = 0; i < shN; i++) left |= sh[i].st < 2; if (!left && found) { found = 0; changed(); } }
