#include "core/filler.h"
#include "core/json.h"
#include "core/net.h"
#include "core/store.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifndef FILLER_LIST
#define FILLER_LIST "https://raw.githubusercontent.com/TeoVecioITA/tizen/filler/v1.json"
#endif
static cJSON *list; static unsigned ver = 1; static int asking; static time_t askAt;
int filler_take(const char *s) { cJSON *j = s ? cJSON_Parse(s) : NULL; if (!j || js_num(j, "v", 0) != 1 || cJSON_GetArraySize(js_arr(j, "a")) < 1) { cJSON_Delete(j); return 0; } cJSON_Delete(list); list = j; ver++; return 1; }
static int kept(long age) { size_t n = 0; char *b = (char *)cache_read(FILLER_LIST, age, &n), *z = b ? realloc(b, n + 1) : NULL; if (!z) { free(b); return 0; } z[n] = 0; int ok = filler_take(z); free(z); return ok; }
static void on_list(int st, const unsigned char *b, size_t len, void *ud) { (void)ud; asking = 0; if (st == 200 && filler_take((const char *)b)) cache_write(FILLER_LIST, b, len); else fprintf(stderr, "[filler] the list did not come (%d)\n", st); }
void filler_ask(void) { time_t now = time(NULL); if (asking || (askAt && now - askAt < (list ? 86400 : 600))) return; askAt = now; if (kept(86400)) return; if (!list) kept(0); asking = 1; net_get(FILLER_LIST, on_list, NULL); }
unsigned filler_version(void) { return ver; }
int filler_skip_on(void) { return !strcmp(store_get("skipFiller", "false"), "true"); }
static int within(const char *r, int n) { while (r && *r) { int a = atoi(r), b = a; const char *c = strchr(r, ','), *d = strchr(r, '-'); if (d && (!c || d < c)) b = atoi(d + 1); if (n >= a && n <= b) return 1; r = c ? c + 1 : NULL; } return 0; }
static int se_of(const cJSON *v, int *s, int *e) { *s = (int)js_num(v, "season", -1); *e = (int)js_num(v, "episode", js_num(v, "number", -1)); return *e >= 0; }
int filler_is(const char *vid, const cJSON *videos) {
  if (!list || !vid) return 0; const char *c = strchr(vid, ':'), *l = strrchr(vid, ':'); const cJSON *a;
  if (strncmp(vid, "tt", 2)) { const char *k = !strncmp(vid, "kitsu:", 6) ? "k" : !strncmp(vid, "mal:", 4) ? "m" : !strncmp(vid, "anilist:", 8) ? "l" : NULL; if (!k || l == c) return 0; int id = atoi(c + 1), n = atoi(l + 1);
    cJSON_ArrayForEach(a, js_arr(list, "a")) if ((int)js_num(a, k, 0) == id) return n <= js_num(a, "n", 0) && within(js_str(a, "f", ""), n); return 0; }
  int s, e, before = -1, all = 0, here = 0, first = 0; size_t idn = c ? (size_t)(c - vid) : 0; if (!idn || sscanf(c + 1, "%d:%d", &s, &e) != 2 || s < 1) return 0;
  cJSON_ArrayForEach(a, js_arr(list, "a")) { const char *i = js_str(a, "i", ""); if (strncmp(i, vid, idn) || i[idn]) continue; int as = (int)js_num(a, "s", 0), o = (int)js_num(a, "o", 0), n = (int)js_num(a, "n", 0), at;
    if (before < 0) { const cJSON *v; before = 0; cJSON_ArrayForEach(v, videos) { int vs, ve; if (!se_of(v, &vs, &ve) || vs < 1) continue; all++; first += vs == 1; here += vs == s; before += vs < s || (vs == s && ve < e); } }
    int one = as == 1 && !o && first < n - 3; /* (one season there, several on the page: counted from the first) */
    if (as && !one) { if (as != s || here < o + n - 3) continue; at = e - o; } else { if (all < o + n - 3) continue; at = before + 1 - o; } /* (episodes missing on the page: numbered some other way, nothing is said) */
    if (at >= 1 && at <= n) return within(js_str(a, "f", ""), at); }
  return 0; }
const cJSON *filler_next(const char *vid, const cJSON *videos, int *skipped) {
  const cJSON *v, *cur = NULL; int n = 0; if (skipped) *skipped = 0; cJSON_ArrayForEach(v, videos) if (!strcmp(js_str(v, "id", ""), vid)) { cur = v; break; } int cs, ce; if (!cur || !se_of(cur, &cs, &ce) || cs == 0) return NULL;
  for (int guard = 0; guard < 400; guard++) { const cJSON *b = NULL; int bs = 0, be = 0; cJSON_ArrayForEach(v, videos) { int s, e; if (!se_of(v, &s, &e) || s == 0 || (cs > 0) != (s > 0)) continue; if ((s > cs || (s == cs && e > ce)) && (!b || s < bs || (s == bs && e < be))) { b = v; bs = s; be = e; } }
    if (!b) return NULL; if (!filler_is(js_str(b, "id", ""), videos)) { if (skipped) *skipped = n; return b; } n++; cs = bs; ce = be; }
  return NULL; }
