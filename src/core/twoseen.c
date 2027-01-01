#include "core/twoseen.h"
#include "core/json.h"
#include "core/profiles.h"
#include "core/store.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static cJSON *own, *picks; static const cJSON *tree; /* own: read from a file, ours to free */
void two_take(cJSON *t, cJSON *p) { cJSON_Delete(own); cJSON_Delete(picks); own = t; tree = t; picks = p; }
void two_open(const char *pid) {
  two_take(NULL, NULL); if (!pid || !*pid || !strcmp(pid, profiles_active()) || !profiles_get(pid)) return;
  cJSON *t = NULL; if (strcmp(pid, PROF_MAIN)) { char f[1200]; int bad = 0; store_writes_wait(); profiles_file_of(pid, f, sizeof f); t = store_read_json(f, &bad); if (!t) return; }
  char k[64]; snprintf(k, sizeof k, "taste:pool:v2:%s", pid); size_t n = 0; char *b = (char *)cache_read(k, 30 * 86400L, &n), *z = b ? realloc(b, n + 1) : NULL; cJSON *p = NULL; if (z) { z[n] = 0; p = cJSON_Parse(z); free(z); } else free(b); /* (core/taste.c: {"p":[["tt..", ...]]}) */
  two_take(t, p); tree = t ? t : store_tree(1); }
int two_on(void) { return tree != NULL; }
int two_out(const char *id) {
  if (!tree) return 0; if (js_num(js_obj(js_obj(tree, "tasteMarks"), id), "m", 0) == 1) return 1; const cJSON *l = js_obj(js_obj(tree, "lib"), id), *s = js_obj(l, "state"); if (!s) return 0;
  return *js_str(s, "lastWatched", "") || js_num(s, "timesWatched", 0) > 0 || js_num(s, "flaggedWatched", 0) > 0; }
int two_likes(const char *id) { if (!tree) return 0; if (js_num(js_obj(js_obj(tree, "tasteMarks"), id), "m", 0) > 1) return 1; const cJSON *e; cJSON_ArrayForEach(e, js_arr(picks, "p")) { const cJSON *i = cJSON_GetArrayItem(e, 0); if (cJSON_IsString(i) && !strcmp(i->valuestring, id)) return 1; } return 0; }
