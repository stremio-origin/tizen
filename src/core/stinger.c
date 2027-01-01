#include "core/stinger.h"
#include "core/i18n.h"
#include "core/json.h"
#include "core/net.h"
#include "core/store.h"
#include "core/tmdb.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define KEEP 16
#define AGE (14 * 86400)
typedef struct { char id[24]; int st, v; time_t at; } Said; /* st: 0 asking, 1 known, 2 no answer (asked again in a while) */
static Said said[KEEP]; static int at;
static Said *of(const char *id) { for (int i = 0; i < KEEP; i++) if (said[i].id[0] && !strcmp(said[i].id, id)) return &said[i]; return NULL; }
static int read_(const cJSON *j) { int v = 0; const cJSON *k; cJSON_ArrayForEach(k, js_arr(j, "keywords")) { const char *n = js_str(k, "name", ""); if (!strcmp(n, "aftercreditsstinger")) v |= STING_AFTER; else if (!strcmp(n, "duringcreditsstinger")) v |= STING_DURING; } return v; }
static void end(char *id, int ok, int v) { Said *s = of(id); if (s) { s->st = ok ? 1 : 2; s->v = v; s->at = time(NULL); } free(id); }
static void on_words(int st, const unsigned char *b, size_t n, void *ud) {
  char *id = ud; cJSON *j = st == 200 ? net_json(b) : NULL; int ok = js_arr(j, "keywords") != NULL, v = ok ? read_(j) : 0; if (ok) { char k[40]; snprintf(k, sizeof k, "sting1:%s", id); cache_write(k, b, n); } net_json_free(j); end(id, ok, v); }
static void on_find(int st, const unsigned char *b, size_t n, void *ud) {
  (void)n; char *id = ud; cJSON *j = st == 200 ? net_json(b) : NULL; int ok = j != NULL, t = (int)js_num(cJSON_GetArrayItem(js_arr(j, "movie_results"), 0), "id", 0); net_json_free(j); if (!t) { end(id, ok, 0); return; }
  char p[64]; snprintf(p, sizeof p, "/movie/%d/keywords", t); if (!tmdb_request(p, on_words, id)) end(id, 0, 0); }
int stinger_of(const char *type, const char *imdb) {
  if (!imdb || strcmp(type, "movie") || strncmp(imdb, "tt", 2) || strlen(imdb) >= sizeof said[0].id || !tmdb_has_key()) return 0;
  Said *s = of(imdb); if (s && s->st == 1) return s->v; if (s && (!s->st || time(NULL) - s->at < 60)) return -1;
  if (!s) { s = &said[at++ % KEEP]; memset(s, 0, sizeof *s); snprintf(s->id, sizeof s->id, "%s", imdb); char k[40]; snprintf(k, sizeof k, "sting1:%s", imdb); size_t len = 0; unsigned char *d = cache_read(k, AGE, &len); cJSON *j = d ? cJSON_ParseWithLength((const char *)d, len) : NULL; free(d); if (j) { s->v = read_(j); s->st = 1; cJSON_Delete(j); return s->v; } }
  s->st = 0; char p[80], *id = strdup(imdb); snprintf(p, sizeof p, "/find/%s?external_source=imdb_id", imdb); if (!id || !tmdb_request(p, on_find, id)) { free(id); s->st = 2; s->at = time(NULL); } return -1; }
const char *stinger_words(int s) { return s <= 0 ? "" : s == STING_DURING ? T("A scene during the credits") : s == STING_AFTER ? T("A scene after the credits") : T("Scenes during and after the credits"); }
