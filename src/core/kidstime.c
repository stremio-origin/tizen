#include "core/kidstime.h"
#include "core/json.h"
#include "core/store.h"
#include <stdio.h>
#include <string.h>
#define NODE "kidsTime" /* {"<profile>":{"m":60,"d":"2027-01-31","s":1200,"x":30}}: minutes a day, the day, what it played of it, minutes given on top */
static cJSON *of(const char *id, int make) { cJSON *n = store_root_node(NODE); if (!cJSON_IsObject(n)) { if (!make) return NULL; store_root_set_node(NODE, cJSON_CreateObject()); n = store_root_node(NODE); } cJSON *o = cJSON_GetObjectItemCaseSensitive(n, id); if (!cJSON_IsObject(o)) { if (!make) return NULL; cJSON_DeleteItemFromObjectCaseSensitive(n, id); o = cJSON_AddObjectToObject(n, id); } return o; }
static void num(cJSON *o, const char *k, double v) { cJSON_DeleteItemFromObjectCaseSensitive(o, k); cJSON_AddNumberToObject(o, k, v); }
static void day(time_t t, char *b) { struct tm m; localtime_r(&t, &m); strftime(b, 12, "%Y-%m-%d", &m); }
static cJSON *today(const char *id, time_t now) { cJSON *o = of(id, 1); char d[12]; day(now, d); if (o && strcmp(js_str(o, "d", ""), d)) { cJSON_DeleteItemFromObjectCaseSensitive(o, "d"); cJSON_AddStringToObject(o, "d", d); num(o, "s", 0); num(o, "x", 0); } return o; }
static void keep(void) { store_root_set_node(NODE, store_root_node(NODE)); }
int kidstime_limit(const char *id) { int m = (int)js_num(of(id, 0), "m", 0); return m > 0 ? m : 0; }
void kidstime_set(const char *id, int m) { cJSON *o = of(id, 1); if (!o) return; num(o, "m", m > 0 ? m : 0); keep(); }
int kidstime_step(int m) { static const int S[] = { 0, 30, 45, 60, 90, 120, 180 }; for (size_t i = 0; i < sizeof S / sizeof *S; i++) if (S[i] > m) return S[i]; return 0; }
double kidstime_left(const char *id, time_t now) { int m = kidstime_limit(id); if (!m) return -1; const cJSON *o = of(id, 0); char d[12]; day(now, d); if (strcmp(js_str(o, "d", ""), d)) return m * 60.0; double l = (m + js_num(o, "x", 0)) * 60 - js_num(o, "s", 0); return l > 0 ? l : 0; }
void kidstime_add(const char *id, time_t now, double s) { if (s <= 0 || !kidstime_limit(id)) return; cJSON *o = today(id, now); if (!o) return; num(o, "s", js_num(o, "s", 0) + s); keep(); }
void kidstime_more(const char *id, time_t now, int m) { cJSON *o = today(id, now); if (!o) return; double lim = js_num(o, "m", 0), x = js_num(o, "x", 0), used = js_num(o, "s", 0) / 60; if (used > lim + x) x = used - lim; num(o, "x", x + m); keep(); } /* (counted from now, whatever was played over) */
