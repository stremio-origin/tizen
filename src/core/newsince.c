#include "core/newsince.h"
#include "core/calendar.h"
#include "core/countdown.h"
#include "core/json.h"
#include "core/notify.h"
#include "core/profiles.h"
#include "core/store.h"
#include "cJSON.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <SDL2/SDL.h>
#define NODE "visit" /* {"last": when the app was last in use, "since": when the visit before this one ended} */
static char who[24]; static double noteAt, calAt; static unsigned calVer; static int calOn;

static void note(double now) { /* the person here, now: a visit begins after a gap, else it goes on */
  cJSON *v = store_node(NODE); double last = cJSON_IsObject(v) ? js_num(v, "last", 0) : 0, since = cJSON_IsObject(v) ? js_num(v, "since", 0) : 0;
  if (last <= 0) since = now - 7 * 86400.0; else if (now - last >= AWAY_GAP || since <= 0) { since = last; fprintf(stderr, "[since] back after %.0f h\n", (now - last) / 3600); }
  cJSON *n = cJSON_CreateObject(); cJSON_AddNumberToObject(n, "last", now); cJSON_AddNumberToObject(n, "since", since); store_set_node(NODE, n); }
double since_when(double now) {
  cJSON *v = store_node(NODE); double s = cJSON_IsObject(v) ? js_num(v, "since", 0) : 0, near = now - SINCE_MIN * 86400.0, far = now - SINCE_MAX * 86400.0;
  return s <= 0 || s > near ? near : s < far ? far : s; }
void since_tick(void (*changed)(void)) {
  double t = SDL_GetTicks() / 1000.0, now = (double)time(NULL); if (!sb_signed_in()) return;
  int other = strcmp(who, profiles_active()) != 0; if (other) { snprintf(who, sizeof who, "%s", profiles_active()); calAt = t + 8; calOn = 0; calVer = cal_version(); }
  if (other || t - noteAt >= 300) { noteAt = t; note(now); } /* (kept every five minutes: the TV cuts the power without a word) */
  /* the Calendar's dates, brought up to date once a visit, in the background: a minute at most, a step a second */
  if (!calAt || t < calAt) return; if (!calOn) { calOn = 1; cal_start(); }
  if (t >= calAt + 60) { calAt = 0; return; }
  cal_tick(); if (calVer != cal_version()) { calVer = cal_version(); if (changed) changed(); } }

/* a series' episodes out since then and since it was last watched: how many, the first and the newest */
typedef struct { int n; char vid[SB_VID]; double first, newest; } Out;
static void out_add(Out *o, const char *vid, double r, double from, double now) { if (r <= from || r > now) return; o->n++; if (r > o->newest) o->newest = r; if (o->n == 1 || r < o->first) { o->first = r; snprintf(o->vid, sizeof o->vid, "%s", vid); } }
static void look(const cJSON *l, double since, double now, Out *o) {
  memset(o, 0, sizeof *o); const char *id = js_str(l, "_id", ""); double w = 0; air_time(js_str(js_obj(l, "state"), "lastWatched", ""), &w); double from = w > since ? w : since; int known = 0;
  const cJSON *e, *eps = cJSON_GetObjectItemCaseSensitive(js_obj(store_node("notifs"), "eps"), id);
  if (cJSON_IsArray(eps)) cJSON_ArrayForEach(e, eps) { known = 1; if (js_num(e, "s", 0) > 0) out_add(o, js_str(e, "id", ""), js_num(e, "r", 0), from, now); } /* (specials are not news) */
  if (known) return; const CalEnt *c; int n = cal_entries(&c);
  for (int i = 0; i < n; i++) if (c[i].kind == CAL_EP && c[i].s != 0 && c[i].videoId[0] && !strcmp(c[i].id, id) && !air_coming(c[i].at, c[i].air, now)) out_add(o, c[i].videoId, c[i].at, from, now); }
static int cmp_new(const void *a, const void *b) { double x = ((const Item *)a)->airAt, y = ((const Item *)b)->airAt; return x > y ? -1 : x < y ? 1 : strcmp(((const Item *)a)->id, ((const Item *)b)->id); } /* (out together: always in the same order) */
int since_items(ItemList *out) {
  memset(out, 0, sizeof *out); cJSON *lib = store_node("lib"); int m = cJSON_IsObject(lib) ? cJSON_GetArraySize(lib) : 0; if (!m) return 0;
  double now = (double)time(NULL), since = since_when(now); const cJSON *l, *hide = store_node("newHide"); int cap = 0;
  cJSON_ArrayForEach(l, lib) { if (!notify_follows(l)) continue; Out o; look(l, since, now, &o); const char *id = js_str(l, "_id", "");
    if (!o.n || (cJSON_IsObject(hide) && o.newest <= js_num(hide, id, 0))) continue;
    if (out->n == cap) { cap = cap ? cap * 2 : 16; Item *g = realloc(out->items, (size_t)cap * sizeof *g); if (!g) break; out->items = g; }
    Item *it = &out->items[out->n++]; memset(it, 0, sizeof *it); snprintf(it->id, sizeof it->id, "%s", id); snprintf(it->type, sizeof it->type, "series"); snprintf(it->name, sizeof it->name, "%s", js_str(l, "name", ""));
    snprintf(it->poster, sizeof it->poster, "%s", js_str(l, "poster", "")); snprintf(it->background, sizeof it->background, "%s", js_str(l, "background", "")); snprintf(it->logo, sizeof it->logo, "%s", js_str(l, "logo", ""));
    snprintf(it->videoId, sizeof it->videoId, "%s", o.vid); it->airAt = o.newest; it->newEp = o.n; }
  if (!out->n) { free(out->items); out->items = NULL; return 0; }
  qsort(out->items, (size_t)out->n, sizeof(Item), cmp_new); if (out->n > 40) out->n = 40; return out->n; }
void since_dismiss(const Item *it) {
  cJSON *n = store_node("newHide"); if (!cJSON_IsObject(n)) { store_set_node("newHide", cJSON_CreateObject()); n = store_node("newHide"); if (!n) return; }
  double old = (double)time(NULL) - (SINCE_MAX + 5) * 86400.0; cJSON *e = n->child; while (e) { cJSON *nx = e->next; if (!cJSON_IsNumber(e) || e->valuedouble < old) cJSON_Delete(cJSON_DetachItemViaPointer(n, e)); e = nx; } /* (too old to be news: forgotten) */
  cJSON_DeleteItemFromObjectCaseSensitive(n, it->id); cJSON_AddNumberToObject(n, it->id, it->airAt); store_set_node("newHide", n); fprintf(stderr, "[since] dismissed %s\n", it->id); }
