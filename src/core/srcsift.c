#include "core/srcsift.h"
#include "core/srcfilter.h"
#include "core/best.h"
#include "core/i18n.h"
#include "core/json.h"
#include "core/store.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const int RES[] = { 0, 2160, 1080 }, GB[] = { 0, 40, 20, 10, 5 };
static int known(const int *l, int n, int v) { for (int i = 0; i < n; i++) if (l[i] == v) return v; return 0; }
Sift sift_get(void) { Sift s;
  s.clean = strcmp(store_get("srcClean", "true"), "false") != 0; s.lang = !strcmp(store_get("srcLang", "false"), "true");
  s.res = known(RES, 3, atoi(store_get("srcRes", "0"))); s.gb = known(GB, 5, atoi(store_get("srcGb", "0"))); return s; }
void sift_set(const Sift *s) { char b[12];
  store_set("srcClean", s->clean ? "true" : "false"); store_set("srcLang", s->lang ? "true" : "false");
  snprintf(b, sizeof b, "%d", s->res); store_set("srcRes", b); snprintf(b, sizeof b, "%d", s->gb); store_set("srcGb", b); }
static int after(const int *l, int n, int v) { for (int i = 0; i < n; i++) if (l[i] == v) return l[(i + 1) % n]; return l[0]; }
void sift_turn(Sift *s, int w) { if (w == 0) s->lang = !s->lang; else if (w == 1) s->res = after(RES, 3, s->res); else if (w == 2) s->gb = after(GB, 5, s->gb); else s->clean = !s->clean; }
const char *sift_lang(void) {
  const char *a = store_get("defaultAudioTrack", ""); if (*a && strcmp(a, "orig") && best_lang_known(a)) return a; /* ("orig": each film in its own) */
  return best_lang_of2(i18n_lang()); }

/* the title opened, as its names say it: the catalog's and the translated one */
static int want(SrcWant *w, const char *type, const char *vid, int season, int episode) {
  memset(w, 0, sizeof *w); char id[SB_ID]; size_t l = strcspn(vid, ":"); if (l >= sizeof id) l = sizeof id - 1; memcpy(id, vid, l); id[l] = 0; w->series = !strcmp(type, "series");
  const cJSON *m = sb_meta_cached(type, id); static const char *const K[] = { "name", "locName", "originalName" };
  for (int i = 0; i < 3; i++) { const char *n = js_str(m, K[i], ""); int had = 0; for (int k = 0; k < w->nname; k++) if (!strcmp(w->name[k], n)) had = 1; if (*n && !had) snprintf(w->name[w->nname++], sizeof w->name[0], "%s", n); }
  const char *ri = js_str(m, "releaseInfo", js_str(m, "year", "")); int y = atoi(ri); if (!y) y = (int)js_num(m, "year", 0);
  if (y > 1880 && y < 2200) { w->year = y; const char *d = ri; while (*d >= '0' && *d <= '9') d++; while (*d && !(*d >= '0' && *d <= '9')) d++; int y2 = atoi(d); if (y2 >= y && y2 < 2200) w->yearEnd = y2; }
  if (season < 2) return 0; int before = 0, mine = 0; const cJSON *v; /* the episode's number counted from the first one */
  cJSON_ArrayForEach(v, js_arr(m, "videos")) { int s = (int)js_num(v, "season", 0), e = (int)js_num(v, "episode", js_num(v, "number", 0)); if (s >= 1 && s < season && e >= 1) before++; else if (s == season && e == episode) mine = 1; }
  return before && mine ? before + episode : 0; }
void sift_judge(const Stream *l, int n, const char *type, const char *vid, unsigned char *why) {
  memset(why, 0, (size_t)(n > 0 ? n : 0)); if (n <= 0 || (strcmp(type, "movie") && strcmp(type, "series"))) return; /* (a channel, a video: nothing to hold it against) */
  int series = !strcmp(type, "series"), season = 0, episode = 0, seen = 0, hit = 0, miss = 0, all1 = 1, named = 0, weak = 0, good = 0;
  if (series && !src_vid_episode(vid, &season, &episode)) season = episode = 0; SrcWant w; int abs = want(&w, type, vid, season, episode);
  for (int i = 0; i < n; i++) { const Stream *x = &l[i]; if (!x->url[0]) continue; seen++; /* (a web page: as it is) */
    if (src_junk(x->name, x->title, x->filename, x->size, series)) { why[i] = SIFT_JUNK; continue; }
    char uf[300], t[1700]; src_url_file(x->url, uf, sizeof uf); snprintf(t, sizeof t, "%s\n%s\n%s", x->title, x->filename, uf);
    if (season > 0) { int s1 = 0, e = src_episode_verdict_abs(t, season, episode, abs, &s1); if (e > 0) hit++; else if (e < 0) { why[i] = SIFT_EPISODE; miss++; if (!s1) all1 = 0; continue; } else if (!e) { char t2[1700]; if (src_episode_dash(t, episode, abs, t2, sizeof t2)) { hit++; snprintf(t, sizeof t, "%s", t2); } } }
    /* another title: only when the source is in no other language than English (a release in Italian carries the
       Italian name, which is not always known here) */
    if (w.nname) { int v = src_title_verdict(t, &w); if (v > 0) named++; else if (v < 0 && !best_lang_foreign(x)) { why[i] = SIFT_TITLE; weak++; continue; } }
    if (src_is_cam(t)) { why[i] = SIFT_CAM; continue; }
    good++; }
  /* an addon that numbers its episodes its own way, or names the title as nobody else does: believed when it does so in
     every answer. Cinema recordings stay while there is next to nothing else */
  int believeEp = !hit && miss == seen && seen >= 3 && all1 && season > 1 && !abs, believeTitle = !named && weak == seen && seen >= 3, keepCam = good < 2;
  for (int i = 0; i < n; i++) if ((why[i] == SIFT_EPISODE && believeEp) || (why[i] == SIFT_TITLE && believeTitle) || (why[i] == SIFT_CAM && keepCam)) why[i] = SIFT_IN; }

int sift_shows(const Sift *s, const Stream *x, int why) {
  if (s->clean && why) return 0; if (!x->url[0]) return 1;
  if (s->lang && !best_lang_named(x, sift_lang()) && (strcmp(sift_lang(), "eng") || best_lang_foreign(x))) return 0; /* (a release in English hardly ever says so) */
  if (!s->res && !s->gb) return 1; char t[2048]; best_stream_info(x, t, sizeof t);
  if (s->res) { const char *r = best_res_of(t); if (strcmp(r ? r : "", s->res == 2160 ? "4K" : "1080p")) return 0; }
  if (s->gb) { double mb = best_size_mb(x); if (mb > s->gb * 1024.0) return 0; } /* (a size nobody says: shown) */
  return 1; }
int sift_clean(StreamGroup *g, const char *type, const char *vid) {
  if (g->n <= 0 || !sift_get().clean) return 0; unsigned char *why = calloc((size_t)g->n, 1); if (!why) return 0; sift_judge(g->items, g->n, type, vid, why); int k = 0, out = 0;
  for (int i = 0; i < g->n; i++) { if (why[i]) { out++; continue; } if (k != i) g->items[k] = g->items[i]; k++; }
  free(why); g->n = k; if (out) fprintf(stderr, "[streams] %s: %d of %d not clean, passed over\n", g->name, out, k + out); return out; }
