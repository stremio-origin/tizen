#include "core/again.h"
#include "core/json.h"
#include "core/store.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#define NODE "again"
static const cJSON *of(const char *id) { const cJSON *a = store_node(NODE); return id && *id && cJSON_IsObject(a) ? cJSON_GetObjectItemCaseSensitive(a, id) : NULL; }
static cJSON *copy(void) { const cJSON *a = store_node(NODE); return cJSON_IsObject(a) ? cJSON_Duplicate(a, 1) : cJSON_CreateObject(); }
/* an episode's place: its season, then its number (the list's order when it has none) */
static double rank(const cJSON *v, int at) { return js_num(v, "season", 1) * 1e6 + js_num(v, "episode", js_num(v, "number", at + 1)); }
int again_special(const cJSON *v) { const cJSON *s = cJSON_GetObjectItemCaseSensitive(v, "season"); return cJSON_IsNumber(s) && s->valuedouble == 0; }
static double aired(const cJSON *v) { const char *r = js_str(v, "released", js_str(v, "firstAired", "")); struct tm t; memset(&t, 0, sizeof t); if (sscanf(r, "%d-%d-%dT%d:%d", &t.tm_year, &t.tm_mon, &t.tm_mday, &t.tm_hour, &t.tm_min) < 3) return 0; t.tm_year -= 1900; t.tm_mon--; return (double)timegm(&t) * 1000; } /* 0: nobody says: out */
static double rank_of(const cJSON *videos, const char *vid, int *special) { int k = 0; const cJSON *v; if (special) *special = 0; if (vid && *vid) cJSON_ArrayForEach(v, videos) { if (!strcmp(js_str(v, "id", ""), vid)) { if (special) *special = again_special(v); return rank(v, k); } k++; } return -1; }
int again_on(const char *id) { return of(id) != NULL; }
void again_start(const char *id, const AgainPlace *was) {
  if (!id || !*id) return; cJSON *a = copy(), *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "v", "");
  if (was && was->vid[0]) { cJSON_AddStringToObject(o, "w", was->vid); cJSON_AddNumberToObject(o, "o", was->off); cJSON_AddNumberToObject(o, "d", was->dur); }
  cJSON_DeleteItemFromObjectCaseSensitive(a, id); cJSON_AddItemToObject(a, id, o); while (cJSON_GetArraySize(a) > AGAIN_MAX) cJSON_DeleteItemFromArray(a, 0); store_set_node(NODE, a); }
int again_stop(const char *id, AgainPlace *was) {
  const cJSON *o = of(id); if (was) memset(was, 0, sizeof *was); if (!o) return 0; if (was) { snprintf(was->vid, sizeof was->vid, "%s", js_str(o, "w", "")); was->off = js_num(o, "o", 0); was->dur = js_num(o, "d", 0); }
  cJSON *a = copy(); cJSON_DeleteItemFromObjectCaseSensitive(a, id); if (cJSON_GetArraySize(a)) store_set_node(NODE, a); else { cJSON_Delete(a); store_remove(NODE); } return 1; }
void again_mark(const char *id, const cJSON *videos, const char *vid, int on) {
  const cJSON *o = of(id); int sp; double r = rank_of(videos, vid, &sp); if (!o || r < 0 || sp) return; double cur = rank_of(videos, js_str(o, "v", ""), NULL); char nv[96] = "";
  if (on) { if (cur >= r) return; snprintf(nv, sizeof nv, "%s", vid); }
  else { if (cur < r) return; double b = -1; int k = 0; const cJSON *v; cJSON_ArrayForEach(v, videos) { double q = rank(v, k++); if (!again_special(v) && q < r && q > b) { b = q; snprintf(nv, sizeof nv, "%s", js_str(v, "id", "")); } } }
  cJSON *a = copy(), *e = cJSON_GetObjectItemCaseSensitive(a, id); cJSON_DeleteItemFromObjectCaseSensitive(e, "v"); cJSON_AddStringToObject(e, "v", nv); store_set_node(NODE, a); }
int again_map(const char *id, const cJSON *videos, int *flags, int max) {
  const cJSON *o = of(id); if (!o) return 0; double cur = rank_of(videos, js_str(o, "v", ""), NULL); int k = 0; const cJSON *v;
  cJSON_ArrayForEach(v, videos) { if (k >= max) break; if (!again_special(v)) flags[k] = rank(v, k) <= cur; k++; } return 1; }
const cJSON *again_first(const cJSON *videos, double now) { const cJSON *v, *b = NULL; double br = 0; int k = 0; cJSON_ArrayForEach(v, videos) { double r = rank(v, k++); if (again_special(v) || aired(v) > now || !js_str(v, "id", "")[0]) continue; if (!b || r < br) { b = v; br = r; } } return b; }
int again_last(const cJSON *videos, const char *vid, double now) { int sp; double r = rank_of(videos, vid, &sp); if (r < 0 || sp) return 0; int k = 0; const cJSON *v; cJSON_ArrayForEach(v, videos) if (rank(v, k++) > r && !again_special(v) && aired(v) <= now) return 0; return 1; }
