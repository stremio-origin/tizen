#include "core/pickme.h"
#include "core/addons.h"
#include "core/folders.h"
#include "core/json.h"
#include "core/taste.h"
#include "core/twoseen.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define NSRC 10
#define FLYING 6        /* pages on their way at once */
#define PAGES 6         /* of one catalog before the first title; four more each time few are left */
#define SOON_S 2.5      /* from here on a dozen will do */
#define WAIT_S 9.0      /* the catalogs not here by then are done without */
#define META_S 5.0
typedef struct { Item it; int run, rated, mine, theirs, gone, fresh; float rating; } Cand; /* run: minutes, 0 not known; mine: a For you pick; fresh: of this year, nobody has rated it: most often announced, not to be had yet */
typedef struct { CatalogDef d; int skip, pages, busy, done, fails, same; } Src;
static Src src_[NSRC];
static struct { PickAsk a; int st, nsrc, flying, most, tries, cur, asked, again; unsigned gen, mgen; double t0, tm, now; Cand *c; int n, cap; } Q; /* t0 < 0: from the next frame (what is shown before a search does not keep the time) */
static char seen[200][SB_ID]; static int nseen; /* proposed already (since the app started, the last 200) */
static uint32_t rnd(void) { static uint32_t s; if (!s) { s = (uint32_t)time(NULL) * 2654435761u; if (!s) s = 1; } s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }

int pick_genres(char (*out)[96], int max) { folds_refresh(); int n, k = 0; FoldSec *s = folds(&n); for (int i = 0; i < n; i++) if (s[i].kind == FS_GENRE) for (int j = 0; j < s[i].n && k < max; j++) snprintf(out[k++], 96, "%s", s[i].f[j].name); return k; } /* (copies: the folders are made again under an open card) */
int pick_fits(int series, int run, int lim) { if (!lim) return 1; if (run <= 0) return 0; return run <= lim + 5 && (series || lim < 60 || run >= 40); } /* (five minutes over are the credits; a short is no film for an evening) */
int pick_state(void) { return Q.st; }
const Item *pick_item(int *m) { if (Q.st != PICK_FOUND) return NULL; if (m) *m = Q.c[Q.cur].run; return &Q.c[Q.cur].it; }
void pick_stop(void) { Q.gen++; Q.mgen++; free(Q.c); Q.c = NULL; Q.n = Q.cap = 0; Q.flying = Q.nsrc = 0; Q.st = PICK_IDLE; two_open(""); }

static int started(const Item *it) { if (lib_item_watched(it)) return 1; const cJSON *s = js_obj(lib_get(it->id), "state"); return *js_str(s, "lastWatched", "") != 0; } /* (a series begun is in Continue Watching: not news) */
static int add(const Item *it, int mine) { /* 1: a new one */
  if (!it->id[0] || !it->name[0]) return 0;
  int film = !strcmp(it->type, "movie"); if (!film && strcmp(it->type, "series")) return 0; if (Q.a.type == (film ? PICK_SERIES : PICK_FILM)) return 0;
  for (int i = 0; i < Q.n; i++) if (!strcmp(Q.c[i].it.id, it->id)) { Q.c[i].mine |= mine; return 0; }
  if (Q.n == Q.cap) { int k = Q.cap ? Q.cap * 2 : 128; Cand *g = k > 2048 ? NULL : realloc(Q.c, (size_t)k * sizeof *g); if (!g) return 0; Q.c = g; Q.cap = k; }
  Cand *c = &Q.c[Q.n]; memset(c, 0, sizeof *c); c->it = *it; c->it.cw = 0; c->it.videoId[0] = 0; c->mine = mine; { int y = atoi(it->metaLine); time_t t = time(NULL); struct tm m; localtime_r(&t, &m); c->theirs = two_likes(it->id); c->gone = started(it) || two_out(it->id) || y > m.tm_year + 1900; c->fresh = y == m.tm_year + 1900; } /* (kept all the same: the next page may hold it again) */
  const char *r = strstr(it->metaLine, "IMDb "); if (r) { c->rating = (float)atof(r + 5); c->rated = c->rating > 0; } c->run = sb_runtime_min(it->metaLine); Q.n++; return 1; }
static int take(ItemList *l, int mine) { int k = 0; taste_hide_list(l); for (int i = 0; i < l->n; i++) k += add(&l->items[i], mine); return k; }
static Src *src_of(void *ud) { uintptr_t u = (uintptr_t)ud; int i = (int)(u & 15); return (u >> 4) == (Q.gen & 0xffffff) && i < Q.nsrc ? &src_[i] : NULL; }
static void on_list(ItemList *l, int more, void *ud) { Src *s = src_of(ud); if (!s || !s->busy) { itemlist_free(l); return; } /* (of another search) */
  s->busy = 0; Q.flying--; if (!l) { if (++s->fails > 1) s->done = 1; return; }
  int got = l->n, all = l->total > got ? l->total : got; s->pages++; s->skip += all; if (!got || more == 0) s->done = 1; int k = take(l, 0); s->same = k || !got ? 0 : s->same + 1; if (s->same > 1) s->done = 1; itemlist_free(l); } /* (two pages of what is here already: a catalog that takes no pages) */
static void on_whole(ItemList *l, int cached, void *ud) { (void)cached; Src *s = src_of(ud); if (!s) { itemlist_free(l); return; } if (s->busy) { s->busy = 0; Q.flying--; } s->done = 1; take(l, 0); itemlist_free(l); } /* (one that does not page: its kept copy, then the fresh one) */

/* by the lot: the better rated, and what this person's taste already picked, come out more often */
static int was_seen(const char *id) { for (int i = 0; i < nseen && i < 200; i++) if (!strcmp(seen[i], id)) return 1; return 0; }
static float weight(const Cand *c, int low) {
  if (c->gone || was_seen(c->it.id)) return 0; int series = !strcmp(c->it.type, "series"), lim = Q.a.minutes; if (c->run > 0 && !pick_fits(series, c->run, lim)) return 0; if (!low && (c->rated ? c->rating < 6 : c->fresh)) return 0;
  float r = c->rating - 5, w = !c->rated ? 0.2f : r < 1 ? 0.3f : r * r; /* (6: 1, 7: 4, 8: 9) */
  if (lim) { if (c->run <= 0) w *= 0.3f; else if (c->run < lim * (series ? 0.5f : 0.6f)) w *= 0.35f; } /* (two hours free: not a film of one) */
  if (c->mine) w *= 3; return c->theirs ? w * (c->mine ? 4 : 3) : w; } /* (liked by both: most of all) */
static int fitting(void) { int k = 0; for (int i = 0; i < Q.n; i++) k += weight(&Q.c[i], 0) > 0 && (!Q.a.minutes || Q.c[i].run > 0); return k; }
static int draw_lot(void) { for (int low = 0; low < 2; low++) { float all = 0; for (int i = 0; i < Q.n; i++) all += weight(&Q.c[i], low); if (all <= 0) continue;
    float at = (float)(rnd() >> 8) / 16777216.0f * all; int last = -1; for (int i = 0; i < Q.n; i++) { float w = weight(&Q.c[i], low); if (w <= 0) continue; last = i; if (at < w) return i; at -= w; } return last; } return -1; }
static void found(void) { snprintf(seen[nseen++ % 200], SB_ID, "%s", Q.c[Q.cur].it.id); Q.st = PICK_FOUND; fprintf(stderr, "[pick] one of %d (%d more would do), in %.1f s\n", Q.n, fitting(), Q.now - Q.t0); }
static void go(void);
static void judge(cJSON *m) { /* the title's page came (NULL: it did not) */
  Cand *c = &Q.c[Q.cur]; Q.asked = 0; Q.mgen++;
  if (m) { if (!c->run) c->run = sb_runtime_min(js_str(m, "runtime", ""));
    if (!c->it.description[0]) snprintf(c->it.description, sizeof c->it.description, "%s", js_str(m, "description", "")); if (!c->it.background[0]) snprintf(c->it.background, sizeof c->it.background, "%s", js_str(m, "background", ""));
    if (!c->it.logo[0]) snprintf(c->it.logo, sizeof c->it.logo, "%s", js_str(m, "logo", "")); char ln[96]; sb_meta_line(m, ln, sizeof ln); if (strlen(ln) > strlen(c->it.metaLine)) snprintf(c->it.metaLine, sizeof c->it.metaLine, "%s", ln); }
  if (!c->gone && pick_fits(!strcmp(c->it.type, "series"), c->run, Q.a.minutes)) { found(); return; } c->gone = 1; go(); }
static void on_page(cJSON *m, void *ud) { if ((unsigned)(uintptr_t)ud != Q.mgen || !Q.asked) return; judge(m); }
static void go(void) { /* the next title drawn */
  Q.cur = Q.tries >= PICK_TRIES ? -1 : draw_lot(); if (Q.cur < 0 && nseen && !Q.again && Q.tries < PICK_TRIES) { Q.again = 1; nseen = 0; Q.cur = draw_lot(); } /* (all of them proposed: from the first again) */
  if (Q.cur < 0) { Q.st = PICK_NONE; fprintf(stderr, "[pick] nothing among %d, %d pages asked\n", Q.n, Q.tries); return; }
  Cand *c = &Q.c[Q.cur]; if (c->run > 0 && c->it.description[0]) { found(); return; }
  Q.tries++; Q.tm = Q.now; Q.asked = 1; Q.mgen++; sb_meta(c->it.type, c->it.id, on_page, (void *)(uintptr_t)Q.mgen); }

/* the catalogs of a genre for films or for series: the folder's own, Cinemeta's best rated after its most seen */
static int best_rated(const FoldSrc *s, FoldSrc *o) { cJSON *a = sb_addons(); const cJSON *ad = a ? cJSON_GetArrayItem(a, s->ai) : NULL, *m = js_obj(ad, "manifest"), *cs = js_arr(m, "catalogs"), *c; if (!cs || strcmp(js_str(m, "id", ""), "com.linvo.cinemeta")) return 0; int ci = 0;
  cJSON_ArrayForEach(c, cs) { int req; const cJSON *opts = NULL, *x; if (!strcmp(js_str(c, "id", ""), "imdbRating") && !strcmp(js_str(c, "type", ""), s->type) && addon_cat_extra(c, "genre", &req, &opts, NULL) && opts) cJSON_ArrayForEach(x, opts) if (cJSON_IsString(x) && !strcmp(x->valuestring, s->genre)) { *o = *s; o->ci = ci; return 1; } ci++; } return 0; }
static int genre_srcs(const Fold *f, int film, FoldSrc *o, int max) { int n = 0; for (int i = 0; i < f->n && n < max; i++) if (!strcmp(f->src[i].type, film ? "movie" : "series")) { o[n++] = f->src[i]; if (n < max && best_rated(&f->src[i], &o[n])) n++; } return n; }
static void put_src(const FoldSrc *f) { if (Q.nsrc >= NSRC) return; Src *s = &src_[Q.nsrc]; memset(s, 0, sizeof *s); if (sb_disc_def_at(f->ai, f->ci, f->genre, &s->d)) Q.nsrc++; }
void pick_start(const PickAsk *a) {
  PickAsk q = *a; pick_stop(); two_open(q.who); Q.a = q; Q.st = PICK_LOOKING; Q.tries = Q.asked = Q.again = 0; Q.cur = -1; Q.most = PAGES; Q.t0 = -1; folds_refresh(); int n; FoldSec *s = folds(&n), *g = NULL; for (int i = 0; i < n; i++) if (s[i].kind == FS_GENRE) g = &s[i];
  int any = !q.genre[0], from[4], nf = 0; if (g && any) { for (int t = 0; t < 40 && nf < 4 && nf < g->n; t++) { int k = (int)(rnd() % (unsigned)g->n), dup = 0; for (int i = 0; i < nf; i++) dup |= from[i] == k; if (!dup) from[nf++] = k; } }
  else if (g) for (int i = 0; i < g->n && !nf; i++) if (!strcmp(g->f[i].name, q.genre)) from[nf++] = i;
  static FoldSrc l[4][2][6]; int nl[4][2] = { { 0 } }; for (int k = 0; k < nf; k++) for (int film = 0; film < 2; film++) nl[k][film] = q.type == (film ? PICK_SERIES : PICK_FILM) ? 0 : genre_srcs(&g->f[from[k]], film, l[k][film], 6);
  for (int turn = 0; turn < 6; turn++) for (int k = 0; k < nf; k++) for (int film = 1; film >= 0; film--) if (turn < nl[k][film]) put_src(&l[k][film][turn]); /* (each genre's first lists first, films and series in turn) */
  if (any) { ItemList r = { 0 }; if (taste_row(&r, 40) > 0) take(&r, 1); itemlist_clear(&r); }
  fprintf(stderr, "[pick] %d catalogs\n", Q.nsrc); }
void pick_next(void) { if (Q.st != PICK_FOUND && Q.st != PICK_NONE) return; Q.st = PICK_LOOKING; Q.tries = Q.again = 0; Q.cur = -1; Q.t0 = -1; if (fitting() < 12) Q.most += 4; }
/* the catalogs read on, a few pages at a time, until there is enough to draw from: 1 when it is time to */
static int gathered(void) {
  int enough = fitting(), first = 0, open = 0; for (int i = 0; i < Q.nsrc; i++) { Src *s = &src_[i]; if (!s->done && !s->pages) first++; if (!s->done && (s->busy || s->pages < Q.most)) open++; }
  double t = Q.now - Q.t0; if (!open || t > WAIT_S || (enough >= PICK_ENOUGH && !first) || (enough >= 12 && t > SOON_S)) return 1;
  for (int i = 0; i < Q.nsrc && Q.flying < FLYING; i++) { Src *s = &src_[i]; if (s->done || s->busy || s->pages >= Q.most || (enough >= PICK_ENOUGH && s->pages)) continue;
    void *ud = (void *)(uintptr_t)(((uintptr_t)(Q.gen & 0xffffff) << 4) | (uintptr_t)i); s->busy = 1; Q.flying++; if (s->d.skip) sb_catalog_page(&s->d, s->skip, on_list, ud); else sb_catalog_url(s->d.url, s->d.type, 100, on_whole, ud); }
  return 0; }
void pick_tick(double now) { Q.now = now; if (Q.st != PICK_LOOKING) return; if (Q.t0 < 0) Q.t0 = now;
  if (Q.asked) { if (now - Q.tm > META_S) judge(NULL); return; }
  if (Q.cur < 0 && gathered()) go(); }
