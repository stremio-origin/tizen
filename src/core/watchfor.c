#include "core/watchfor.h"
#include "core/json.h"
#include "core/store.h"
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define NODE "watchFor"
static unsigned tok; static int out_, good; static double outAt; static char outId[SB_ID];
static cJSON *node(void) { cJSON *n = store_node(NODE); if (cJSON_IsObject(n)) return n; store_set_node(NODE, cJSON_CreateObject()); return store_node(NODE); }
static cJSON *of(const char *id) { cJSON *n = store_node(NODE); return cJSON_IsObject(n) ? cJSON_GetObjectItemCaseSensitive(n, id) : NULL; }
static void num(cJSON *o, const char *k, double v) { cJSON_DeleteItemFromObjectCaseSensitive(o, k); cJSON_AddNumberToObject(o, k, v); }
int watchfor_has(const char *id) { return of(id) != NULL; }
int watchfor_offer(const Item *it) { if (strcmp(it->type, "movie") || strncmp(it->id, "tt", 2)) return 0; if (watchfor_has(it->id)) return 1; int y = atoi(it->metaLine); if (!y) { cJSON *m = sb_meta_cached(it->type, it->id); char ln[160] = ""; if (!m) return 0; sb_meta_line(m, ln, sizeof ln); y = atoi(ln); } /* (a card with no year, the Library's: its page says it) */ time_t t = time(NULL); struct tm m; localtime_r(&t, &m); return (!y || y >= m.tm_year + 1899) && !lib_item_watched(it); }
int watchfor_toggle(const Item *it) {
  cJSON *n = node(); if (!n || !it->id[0]) return -1; if (of(it->id)) { cJSON_DeleteItemFromObjectCaseSensitive(n, it->id); store_set_node(NODE, n); if (!strcmp(outId, it->id)) { tok++; out_ = 0; } return 0; }
  if (cJSON_GetArraySize(n) >= WATCHFOR_MAX) return -1; cJSON *o = cJSON_CreateObject(); const struct { const char *k, *v; } F[] = { { "name", it->name }, { "poster", it->poster }, { "bg", it->background }, { "logo", it->logo }, { "meta", it->metaLine } };
  for (size_t k = 0; k < sizeof F / sizeof *F; k++) if (F[k].v[0]) cJSON_AddStringToObject(o, F[k].k, F[k].v); cJSON_AddItemToObject(n, it->id, o); store_set_node(NODE, n); return 1; }
static int word(const char *l, const char *w) { size_t k = strlen(w); for (const char *p = l; (p = strstr(p, w)); p++) if ((p == l || !isalnum((unsigned char)p[-1])) && !isalnum((unsigned char)p[k])) return 1; return 0; }
int watchfor_good(const Stream *s) {
  char l[1700]; snprintf(l, sizeof l, "%s %s %s", s->name, s->title, s->filename); for (char *p = l; *p; p++) *p = *p == '.' || *p == '_' || *p == '-' || *p == '\n' ? ' ' : (char)((unsigned char)*p < 128 ? tolower((unsigned char)*p) : *p);
  static const char *const CAM[] = { "cam", "camrip", "hdcam", "ts", "hdts", "telesync", "tc", "hdtc", "telecine", "scr", "screener", "dvdscr", "trailer", "sample" }, *const SRC[] = { "web", "webdl", "webrip", "bluray", "blu ray", "bdrip", "brrip", "bdremux", "remux" }, *const RES[] = { "720p", "1080p", "1080i", "2160p", "4k" };
  for (size_t i = 0; i < sizeof CAM / sizeof *CAM; i++) if (word(l, CAM[i])) return 0; int a = 0, b = 0; for (size_t i = 0; i < sizeof SRC / sizeof *SRC; i++) a |= word(l, SRC[i]); for (size_t i = 0; i < sizeof RES / sizeof *RES; i++) b |= word(l, RES[i]); return a && b; }
static void on_part(StreamGroup *g, int i, void *ud) { (void)i; if (!g) return; if ((unsigned)(uintptr_t)ud == tok && out_) for (int k = 0; k < g->n; k++) good += watchfor_good(&g->items[k]); free(g->items); g->items = NULL; g->n = 0; } /* (the list is the callback's to free) */
static void on_done(int total, void *ud) { if ((unsigned)(uintptr_t)ud != tok || !out_) return; out_ = total < 0 ? 3 : 2; }
static int by_new(const void *a, const void *b) { double x = ((const Item *)a)->airAt, y = ((const Item *)b)->airAt; return x > y ? -1 : x < y; }
static void item_of(const cJSON *e, Item *it) { memset(it, 0, sizeof *it); snprintf(it->id, sizeof it->id, "%s", e->string); snprintf(it->type, sizeof it->type, "movie");
  snprintf(it->name, sizeof it->name, "%s", js_str(e, "name", "")); snprintf(it->poster, sizeof it->poster, "%s", js_str(e, "poster", "")); snprintf(it->background, sizeof it->background, "%s", js_str(e, "bg", "")); snprintf(it->logo, sizeof it->logo, "%s", js_str(e, "logo", "")); snprintf(it->metaLine, sizeof it->metaLine, "%s", js_str(e, "meta", "")); }
int watchfor_items(ItemList *o) {
  memset(o, 0, sizeof *o); const cJSON *n = store_node(NODE), *e; int m = cJSON_IsObject(n) ? cJSON_GetArraySize(n) : 0; if (!m || !(o->items = calloc((size_t)m, sizeof(Item)))) return 0;
  cJSON_ArrayForEach(e, n) { double ok = js_num(e, "ok", 0); if (ok <= 0 || o->n >= m) continue; Item *it = &o->items[o->n]; item_of(e, it); if (lib_item_watched(it)) continue;
     it->airAt = ok; o->n++; }
  if (!o->n) { free(o->items); o->items = NULL; return 0; } qsort(o->items, (size_t)o->n, sizeof(Item), by_new); for (int i = 0; i < o->n; i++) o->items[i].airAt = 0; o->total = o->n; return o->n; }
void watchfor_tick(double now, int quiet, void (*changed)(void), void (*tell)(const Item *)) {
  if (out_) { cJSON *e = of(outId); if (!e) { out_ = 0; tok++; return; } if (out_ == 1 && good < WATCHFOR_NEED && now - outAt < 45 && now >= outAt) return;
    int found = good >= WATCHFOR_NEED; out_ = 0; tok++; if (found) num(e, "ok", now); num(e, "chk", now); fprintf(stderr, "[watchfor] %d good sources\n", good); Item f; item_of(e, &f); store_set_node(NODE, store_node(NODE)); if (found) { if (changed) changed(); if (tell) tell(&f); } return; }
  static double lookAt; if (!quiet || (now >= lookAt && now - lookAt < 5)) return; lookAt = now; cJSON *n = store_node(NODE), *e, *who = NULL; if (!cJSON_IsObject(n)) return; double old = now;
  for (e = n->child; e;) { cJSON *nx = e->next; Item it; memset(&it, 0, sizeof it); snprintf(it.id, sizeof it.id, "%s", e->string); snprintf(it.type, sizeof it.type, "movie"); if (js_num(e, "ok", 0) > 0 && lib_item_watched(&it)) { cJSON_Delete(cJSON_DetachItemViaPointer(n, e)); store_set_node(NODE, n); if (changed) changed(); return; } /* (watched: no longer waited for) */
    double c = js_num(e, "chk", 0); if (c > now) c = 0; if (js_num(e, "ok", 0) <= 0 && now - c >= WATCHFOR_EVERY && c < old) { old = c; who = e; } e = nx; }
  if (!who) return; snprintf(outId, sizeof outId, "%s", who->string); out_ = 1; good = 0; outAt = now; tok++; sb_streams("movie", outId, on_part, on_done, (void *)(uintptr_t)tok); }
