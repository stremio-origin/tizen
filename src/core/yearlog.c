#include "core/yearlog.h"
#include "core/json.h"
#include "core/store.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NODE "yearLog" /* {"2027":{"at":first,"m":[12 x seconds],"f":films,"e":episodes,"x":{"series":1},"g":{"Drama":s},"a":{"Name":s},"t":{"tt1":{"n":"Name","s":s}}}} */
#define MANY 400
static cJSON *year(int y, int make) { cJSON *n = store_node(NODE); if (!cJSON_IsObject(n)) { if (!make) return NULL; store_set_node(NODE, cJSON_CreateObject()); n = store_node(NODE); } char k[8]; snprintf(k, sizeof k, "%d", y); cJSON *o = cJSON_GetObjectItemCaseSensitive(n, k); if (cJSON_IsObject(o)) return o; if (!make) return NULL;
  o = cJSON_CreateObject(); cJSON *m = cJSON_AddArrayToObject(o, "m"); for (int i = 0; i < 12; i++) cJSON_AddItemToArray(m, cJSON_CreateNumber(0)); cJSON_AddItemToObject(n, k, o); for (cJSON *e = n->child; e;) { cJSON *nx = e->next; if (atoi(e->string) < y - 2) cJSON_Delete(cJSON_DetachItemViaPointer(n, e)); e = nx; } return o; }
static cJSON *now_(time_t t, struct tm *m) { localtime_r(&t, m); if (m->tm_year < 125) return NULL; cJSON *o = year(m->tm_year + 1900, 1); if (o && js_num(o, "at", 0) <= 0) { cJSON_DeleteItemFromObjectCaseSensitive(o, "at"); cJSON_AddNumberToObject(o, "at", (double)t); } return o; } /* (a TV whose clock is not set yet: nothing) */
static void keep(void) { store_set_node(NODE, store_node(NODE)); }
static void num(cJSON *o, const char *k, double v) { cJSON *e = cJSON_GetObjectItemCaseSensitive(o, k); if (cJSON_IsNumber(e)) cJSON_SetNumberValue(e, v); else { cJSON_DeleteItemFromObjectCaseSensitive(o, k); cJSON_AddNumberToObject(o, k, v); } }
static cJSON *sub(cJSON *o, const char *k) { cJSON *e = cJSON_GetObjectItemCaseSensitive(o, k); if (cJSON_IsObject(e)) return e; cJSON_DeleteItemFromObjectCaseSensitive(o, k); return cJSON_AddObjectToObject(o, k); }
static double val(const cJSON *e) { return cJSON_IsObject(e) ? js_num(e, "s", 0) : cJSON_IsNumber(e) ? e->valuedouble : 0; }
static void prune(cJSON *o) { while (cJSON_GetArraySize(o) > MANY) { cJSON *e, *low = NULL; cJSON_ArrayForEach(e, o) if (!low || val(e) < val(low)) low = e; cJSON_Delete(cJSON_DetachItemViaPointer(o, low)); } } /* (the ones with the least time) */
static void plus(cJSON *o, const char *k, double s) { if (*k) num(o, k, js_num(o, k, 0) + s); }
/* the names under a key of the title's page (a list of words, or the addon's links of that kind) */
static void each(cJSON *o, const cJSON *meta, const char *key, const char *key2, const char *cat, int max, double s) {
  const cJSON *a = js_arr(meta, key), *e; int n = 0; if (!a) a = js_arr(meta, key2); cJSON_ArrayForEach(e, a) if (cJSON_IsString(e) && n < max) { plus(o, e->valuestring, s); n++; }
  if (!n) cJSON_ArrayForEach(e, js_arr(meta, "links")) if (n < max && (!strcmp(js_str(e, "category", ""), cat) || (*cat == 'G' && !strcmp(js_str(e, "category", ""), "Genre")))) { plus(o, js_str(e, "name", ""), s); n++; } }
void yearlog_watch(const char *id, const char *name, const cJSON *meta, time_t t, double s) {
  struct tm m; if (s <= 0 || s > 3600 || !id || !*id) return; cJSON *o = now_(t, &m); if (!o) return; cJSON *mo = cJSON_GetArrayItem(js_arr(o, "m"), m.tm_mon); if (mo) cJSON_SetNumberValue(mo, mo->valuedouble + s);
  cJSON *ts = sub(o, "t"), *e = sub(ts, id); if (name && *name && strcmp(js_str(e, "n", ""), name)) { cJSON_DeleteItemFromObjectCaseSensitive(e, "n"); cJSON_AddStringToObject(e, "n", name); } num(e, "s", js_num(e, "s", 0) + s); prune(ts);
  cJSON *g = sub(o, "g"), *a = sub(o, "a"); each(g, meta, "genres", "genre", "Genres", 4, s); each(a, meta, "cast", "actors", "Cast", 5, s); prune(g); prune(a); keep(); }
void yearlog_done(int film, time_t t) { struct tm m; cJSON *o = now_(t, &m); if (!o) return; const char *k = film ? "f" : "e"; num(o, k, js_num(o, k, 0) + 1); keep(); }
void yearlog_series(const char *id, time_t t) { struct tm m; cJSON *o = now_(t, &m); if (!o || !*id) return; num(sub(o, "x"), id, 1); keep(); }
static int top(const cJSON *o, YearTop *out, int max) { int n = 0; const cJSON *e; cJSON_ArrayForEach(e, o) { double s = val(e); if (s <= 0) continue; int at = n; while (at > 0 && out[at - 1].s < s) at--; if (at >= max) continue; if (n < max) n++; memmove(out + at + 1, out + at, (size_t)(n - at - 1) * sizeof *out); snprintf(out[at].name, sizeof out[at].name, "%s", cJSON_IsObject(e) ? js_str(e, "n", "") : e->string); out[at].s = s; } return n; }
int yearlog_sum(int y, YearSum *o) {
  memset(o, 0, sizeof *o); o->year = y; const cJSON *n = year(y, 0); if (!n) return 0; for (int i = 0; i < 12; i++) { const cJSON *e = cJSON_GetArrayItem(js_arr(n, "m"), i); o->month[i] = cJSON_IsNumber(e) ? e->valuedouble : 0; o->secs += o->month[i]; }
  o->films = (int)js_num(n, "f", 0); o->eps = (int)js_num(n, "e", 0); o->series = cJSON_GetArraySize(js_obj(n, "x")); o->titles = cJSON_GetArraySize(js_obj(n, "t")); o->from = (time_t)js_num(n, "at", 0); o->ng = top(js_obj(n, "g"), o->g, 4); o->na = top(js_obj(n, "a"), o->a, 5); o->nt = top(js_obj(n, "t"), o->t, 3); return o->secs > 0 || o->films || o->eps; }
