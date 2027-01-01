#include "core/tonight.h"
#include "core/app.h"
#include "core/best.h"
#include "core/json.h"
#include "core/store.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NODE "tonight"
static const cJSON *node(void) { return store_node(NODE); }
static cJSON *copy(void) { const cJSON *a = node(); return cJSON_IsArray(a) ? cJSON_Duplicate(a, 1) : cJSON_CreateArray(); }
int tonight_n(void) { const cJSON *a = node(); int n = cJSON_IsArray(a) ? cJSON_GetArraySize(a) : 0; return n > TONIGHT_MAX ? TONIGHT_MAX : n; }
static void put(cJSON *o, const char *k, const char *v) { cJSON_DeleteItemFromObjectCaseSensitive(o, k); if (v[0]) cJSON_AddStringToObject(o, k, v); }
int tonight_at(int i, NightItem *o) {
  memset(o, 0, sizeof *o); if (i < 0 || i >= tonight_n()) return 0; const cJSON *e = cJSON_GetArrayItem(node(), i);
#define S_(f, k) snprintf(o->f, sizeof o->f, "%s", js_str(e, k, ""))
  S_(type, "type"); S_(id, "id"); S_(vid, "vid"); S_(name, "name"); S_(poster, "poster"); S_(bg, "bg"); S_(logo, "logo"); S_(se, "se");
#undef S_
  o->min = (int)js_num(e, "min", 0); return 1; }
static int find(const char *id, const char *vid) { int k = 0; const cJSON *e; cJSON_ArrayForEach(e, node()) { if (!strcmp(js_str(e, "id", ""), id) && (!vid || !strcmp(js_str(e, "vid", ""), vid))) return k; k++; } return -1; }
int tonight_has(const char *id) { return find(id, NULL) >= 0; }
/* ---- what is not known when a card is held: a series' episode, the length ---- */
static int aired(const cJSON *v) { const char *r = js_str(v, "released", ""); struct tm t; memset(&t, 0, sizeof t); if (sscanf(r, "%d-%d-%d", &t.tm_year, &t.tm_mon, &t.tm_mday) != 3) return 1; t.tm_year -= 1900; t.tm_mon--; return timegm(&t) <= time(NULL); }
static void label(const cJSON *v, char *o, size_t cap) { int s = (int)js_num(v, "season", -1), e = (int)js_num(v, "episode", js_num(v, "number", -1)); o[0] = 0; if (e < 0) return; if (s >= 0) snprintf(o, cap, "S%d \xc2\xb7 E%d", s, e); else snprintf(o, cap, "E%d", e); }
static const cJSON *of_vid(const cJSON *vs, const char *vid) { const cJSON *v; cJSON_ArrayForEach(v, vs) if (!strcmp(js_str(v, "id", ""), vid)) return v; return NULL; }
/* the episode they are at: the one left halfway, else the first not seen; past the ones already in the list */
static const cJSON *episode(const cJSON *m, const char *type, const char *id) {
  const cJSON *vs = js_arr(m, "videos"), *v, *best = NULL; int nv = cJSON_GetArraySize(vs); if (!nv) return NULL;
  Item it; memset(&it, 0, sizeof it); snprintf(it.id, sizeof it.id, "%s", id); snprintf(it.type, sizeof it.type, "%s", type); CwInfo ci; memset(&ci, 0, sizeof ci);
  if (lib_cw_info(&it, &ci) && ci.vid[0] && find(id, ci.vid) < 0 && (v = of_vid(vs, ci.vid))) return v;
  int *seen = calloc((size_t)(nv > WATCH_MAX ? nv : WATCH_MAX), sizeof *seen), k = 0; if (!seen) return NULL; lib_ep_watched_map(lib_get(id), vs, seen); double bk = 0;
  cJSON_ArrayForEach(v, vs) { int s = (int)js_num(v, "season", 1), at = k++; if (s < 1 || (at < WATCH_MAX && seen[at]) || !aired(v) || !js_str(v, "id", "")[0] || find(id, js_str(v, "id", "")) >= 0) continue; double key = s * 1e5 + js_num(v, "episode", js_num(v, "number", at + 1)); if (!best || key < bk) { best = v; bk = key; } }
  free(seen); return best; }
static int learn(int i) { /* 1: changed */
  NightItem x; if (!tonight_at(i, &x) || (x.vid[0] && x.min && (x.se[0] || strcmp(x.type, "series")))) return 0; const cJSON *m = sb_meta_cached(x.type, x.id); if (!m) return 0;
  const cJSON *v = NULL; if (!strcmp(x.type, "series")) { v = x.vid[0] ? of_vid(js_arr(m, "videos"), x.vid) : episode(m, x.type, x.id); if (!v && !x.vid[0]) { tonight_remove(i); return 1; } } /* (nothing left to see of it) */
  cJSON *a = copy(), *o = cJSON_GetArrayItem(a, i); int d = best_dur(m, x.type), ch = 0; char se[32] = "";
  if (d > 0 && d != x.min) { cJSON_DeleteItemFromObjectCaseSensitive(o, "min"); cJSON_AddNumberToObject(o, "min", d); ch = 1; }
  if (v) { label(v, se, sizeof se); if (strcmp(se, x.se)) { put(o, "se", se); ch = 1; } if (!x.vid[0]) { put(o, "vid", js_str(v, "id", "")); ch = 1; } }
  if (ch) store_set_node(NODE, a); else cJSON_Delete(a); return ch; }
static void on_meta(cJSON *m, void *ud) { (void)m; (void)ud; }
int tonight_tick(double now) {
  static double at; static struct { char id[SB_ID]; double at; } asked[TONIGHT_MAX]; static int an; if (now - at < 0.5 && now >= at) return 0; at = now; int ch = 0;
  for (int i = 0; i < tonight_n(); i++) { NightItem x; tonight_at(i, &x); if (x.vid[0] && x.min) { if (x.se[0] || strcmp(x.type, "series") || !sb_meta_cached(x.type, x.id)) continue; }
    if (sb_meta_cached(x.type, x.id)) { int n = tonight_n(); ch |= learn(i); if (tonight_n() < n) i--; continue; }
    int k = 0; while (k < TONIGHT_MAX && strcmp(asked[k].id, x.id)) k++; if (k < TONIGHT_MAX && now - asked[k].at < 20 && now >= asked[k].at) continue; if (k == TONIGHT_MAX) k = an++ % TONIGHT_MAX;
    snprintf(asked[k].id, sizeof asked[k].id, "%s", x.id); asked[k].at = now; sb_meta(x.type, x.id, on_meta, NULL); }
  return ch; }

int tonight_add(const Item *it) {
  if (!it->id[0]) return -1; int series = !strcmp(it->type, "series"); const char *vid = it->videoId[0] && strcmp(it->videoId, it->id) ? it->videoId : series ? "" : it->id;
  int cardEp = series && !it->ep && !it->cw; if (cardEp) vid = ""; /* (a show's card: the episode is worked out; held in Continue Watching, or an episode: that one) */
  if (series && !it->ep && vid[0] && find(it->id, vid) >= 0) vid = ""; /* (held again: one more episode) */
  int at = vid[0] ? find(it->id, vid) : -1; if (at >= 0) return at; if (tonight_n() >= TONIGHT_MAX) return -1;
  cJSON *a = copy(), *o = cJSON_CreateObject(); put(o, "type", it->type); put(o, "id", it->id); put(o, "vid", vid); put(o, "name", it->name); put(o, "poster", it->poster); put(o, "bg", it->background); put(o, "logo", it->logo);
  cJSON_AddItemToArray(a, o); store_set_node(NODE, a); int i = tonight_n() - 1, n = tonight_n(); learn(i); return tonight_n() == n ? i : -1; }
void tonight_remove(int i) { if (i < 0 || i >= tonight_n()) return; cJSON *a = copy(); cJSON_DeleteItemFromArray(a, i); store_set_node(NODE, a); }
void tonight_move(int i, int to) { int n = tonight_n(); if (i < 0 || to < 0 || i >= n || to >= n || i == to) return; cJSON *a = copy(), *e = cJSON_DetachItemFromArray(a, i); if (to >= cJSON_GetArraySize(a)) cJSON_AddItemToArray(a, e); else cJSON_InsertItemInArray(a, to, e); store_set_node(NODE, a); }
void tonight_seen(const char *id, const char *vid) { int i = find(id, vid); if (i >= 0) tonight_remove(i); }
/* the one after it; played out of turn, the last one: the first of the others */
static int after(const char *id, const char *vid) { int i = find(id, vid), n = tonight_n(); if (i < 0 || n < 2) return -1; return i + 1 < n ? i + 1 : 0; }
int tonight_after(const char *id, const char *vid, NightItem *o) { int k = after(id, vid); return k >= 0 && tonight_at(k, o) && o->vid[0]; }

int tonight_minutes(int i) {
  NightItem x; if (!tonight_at(i, &x)) return 0; int d = x.min ? x.min : strcmp(x.type, "series") ? 110 : 45;
  CwInfo ci; memset(&ci, 0, sizeof ci); Item it = tonight_item(&x); if (x.vid[0] && lib_cw_info(&it, &ci) && !strcmp(ci.vid, x.vid) && ci.pct > 0 && ci.pct < 1) { int l = ci.leftMin > 0 ? (int)(ci.leftMin + 0.5f) : (int)(d * (1 - ci.pct) + 0.5f); return l < 1 ? 1 : l; } /* (left halfway: the rest) */
  return d; }
time_t tonight_start(int i, time_t now) { for (int k = 0; k < i && k < tonight_n(); k++) now += tonight_minutes(k) * 60; return now; }
time_t tonight_end_after(const char *id, const char *vid, time_t now) { int me = find(id, vid); for (int k = 0; k < tonight_n(); k++) if (k != me) now += tonight_minutes(k) * 60; return now; }
void tonight_hm(time_t t, char *o, size_t cap) { struct tm m; localtime_r(&t, &m); app_fmt_hm(m.tm_hour, m.tm_min, o, cap); }
Item tonight_item(const NightItem *x) { Item it; memset(&it, 0, sizeof it); snprintf(it.type, sizeof it.type, "%s", x->type); snprintf(it.id, sizeof it.id, "%s", x->id); snprintf(it.name, sizeof it.name, "%s", x->name); snprintf(it.poster, sizeof it.poster, "%s", x->poster); snprintf(it.background, sizeof it.background, "%s", x->bg); snprintf(it.logo, sizeof it.logo, "%s", x->logo); if (strcmp(x->vid, x->id)) snprintf(it.videoId, sizeof it.videoId, "%s", x->vid); return it; }
int tonight_items(ItemList *out) { memset(out, 0, sizeof *out); int n = tonight_n(); if (!n || !(out->items = calloc((size_t)n, sizeof(Item)))) return 0;
  for (int i = 0; i < n; i++) { NightItem x; tonight_at(i, &x); int had = 0; for (int k = 0; k < out->n; k++) had |= !strcmp(out->items[k].id, x.id); if (!had) { out->items[out->n] = tonight_item(&x); out->items[out->n++].night = 1; } } /* (a series once, at its first episode) */
  out->total = out->n; return out->n; }
