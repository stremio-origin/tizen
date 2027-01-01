/* tests/calendar: which series' episodes get on the calendar (src/core/calendar.c), whatever number and kind they were saved under */
#include "core/calendar.c"
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
static unsigned ticks = 5000, libV = 1; unsigned SDL_GetTicks(void) { return ticks; }
static cJSON *LIB, *ADD; cJSON *store_node(const char *k) { return !strcmp(k, "lib") ? LIB : NULL; }
unsigned lib_version(void) { return libV; } int sb_signed_in(void) { return 1; } cJSON *sb_addons(void) { return ADD; } int sb_addon_on(const cJSON *a) { return !js_bool(a, "off", 0); }
cJSON *lib_get(const char *id) { return cJSON_GetObjectItemCaseSensitive(LIB, id); } int lib_movie_watched(const cJSON *l) { (void)l; return 0; }
unsigned char *cache_read(const char *k, long a, size_t *n) { (void)k; (void)a; *n = 0; return NULL; } void cache_write(const char *k, const unsigned char *b, size_t n) { (void)k; (void)b; (void)n; }
int coll_of(const char *t, const char *i, char *k, size_t c, const char **n) { (void)t; (void)i; (void)k; (void)c; (void)n; return -1; } const Coll *coll_get(const char *k) { (void)k; return NULL; }
int tmdb_has_key(void) { return 0; } const char *T(const char *k) { return k; } const char *T1(const char *e, const char *k, const char *v) { (void)k; (void)v; return e; } const char *T2(const char *e, const char *a, const char *b, const char *c, const char *d) { (void)a; (void)b; (void)c; (void)d; return e; }
void sb_fmt_runtime(int m, char *o, size_t c) { snprintf(o, c, "%d", m); }
cJSON *net_json(const unsigned char *b) { return cJSON_Parse((const char *)b); } void net_json_free(cJSON *j) { cJSON_Delete(j); }
/* addons: which numbers each answers for */
int addon_serves(const cJSON *ad, const char *res, const char *type, const char *id) { (void)type; const cJSON *p; const cJSON *m = js_obj(ad, "manifest"); int r = 0; cJSON_ArrayForEach(p, js_arr(m, "resources")) r |= !strcmp(p->valuestring, res); if (!r) return 0; cJSON_ArrayForEach(p, js_arr(m, "idPrefixes")) if (!strncmp(id, p->valuestring, strlen(p->valuestring))) return 1; return 0; }
void addon_base(const cJSON *ad, char *o, size_t c) { snprintf(o, c, "%s", js_str(ad, "base", "")); } void addon_query(const cJSON *ad, char *o, size_t c) { (void)ad; (void)c; o[0] = 0; } void addon_q_add(char *u, size_t c, const char *q) { (void)u; (void)c; (void)q; } const char *addon_name(const cJSON *ad) { return js_str(ad, "base", ""); }
void addon_url(char *o, size_t c, const char *b, const char *r, const char *t, const char *i, const char *e) { snprintf(o, c, "%s/%s/%s/%s%s%s", b, r, t, i, e ? "/" : "", e ? e : ""); } void addon_extra_add(char *e, size_t c, const char *n, const char *v) { snprintf(e, c, "%s=%s", n, v); }
/* the network: held until answered */
static struct { char url[4096]; NetCb cb; void *ud; } Q[64]; static int nQ, asked;
unsigned net_get(const char *u, NetCb cb, void *ud) { snprintf(Q[nQ].url, sizeof Q[0].url, "%s", u); Q[nQ].cb = cb; Q[nQ++].ud = ud; asked++; return 1; }
static struct { const char *has, *body; } A[24]; static int nA; static int most;
static void flush(void) { for (int g = 0; nQ && g < 200; g++) { if (nQ > most) most = nQ; char u[4096]; NetCb cb = Q[0].cb; void *ud = Q[0].ud; snprintf(u, sizeof u, "%s", Q[0].url); memmove(Q, Q + 1, sizeof Q[0] * (size_t)--nQ); const char *b = NULL; for (int i = 0; i < nA && !b; i++) if (strstr(u, A[i].has)) b = A[i].body; cb(b ? 200 : 404, (const unsigned char *)(b ? b : ""), b ? strlen(b) : 0, ud); ticks += 1100; cal_tick(); } }
static void pass(int s) { for (int i = 0; i < s; i++) { ticks += 1100; cal_tick(); flush(); } }
static void save(const char *id, const char *type, const char *name) { cJSON *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "_id", id); cJSON_AddStringToObject(o, "type", type); cJSON_AddStringToObject(o, "name", name); cJSON_AddStringToObject(o, "_mtime", "2026-12-31T10:00:00Z"); cJSON_AddItemToObject(LIB, id, o); libV++; }
static const CalEnt *find(const char *id) { const CalEnt *l; int n = cal_entries(&l); for (int i = 0; i < n; i++) if (!strcmp(l[i].id, id)) return &l[i]; return NULL; }
static char *day(int ahead) { static char b[4][40]; static int r; char *o = b[r++ & 3]; time_t t = time(NULL) + ahead * 86400L; struct tm g; gmtime_r(&t, &g); strftime(o, 40, "%Y-%m-%dT00:00:00.000Z", &g); return o; }
static const char *body(const char *fmt, const char *d) { char *o = malloc(1024); snprintf(o, 1024, fmt, d); return o; }
int main(void) {
  LIB = cJSON_CreateObject(); ADD = cJSON_Parse("[{\"base\":\"cine\",\"manifest\":{\"resources\":[\"catalog\",\"meta\"],\"idPrefixes\":[\"tt\"],\"catalogs\":[{\"type\":\"series\",\"id\":\"calendar-videos\",\"extra\":[{\"name\":\"calendarVideosIds\"}]}]}},"
    "{\"base\":\"aio\",\"manifest\":{\"resources\":[\"meta\"],\"idPrefixes\":[\"mal:\",\"tt\",\"tvdb:\"],\"catalogs\":[]}},{\"base\":\"kit\",\"manifest\":{\"resources\":[\"meta\"],\"idPrefixes\":[\"mal:\",\"kitsu:\"],\"catalogs\":[]}}]");
  A[nA].has = "cine/catalog"; A[nA++].body = body("{\"metasDetailed\":[null,{\"id\":\"tt1\",\"name\":\"One\",\"videos\":[{\"id\":\"tt1:1:1\",\"season\":1,\"episode\":1,\"released\":\"%s\"}]},{\"id\":\"tt3\",\"name\":\"Kagurabachi\",\"videos\":[{\"id\":\"tt3:1:1\",\"season\":1,\"episode\":1,\"released\":\"2027-04-03T00:00:00.000Z\"}]}]}", day(5));
  save("tt1", "series", "One"); cal_start(); flush(); pass(3); CHECK(find("tt1") && find("tt1")->air == AIR_DAY, "a series Cinemeta knows"); int before = asked; pass(5); CHECK(asked == before, "not asked again and again (%d)", asked - before); CHECK(!find("tt3"), "one not in the Library stays out");
  /* saved while the tab is open: it comes at once */
  save("tt3", "series", "Kagurabachi"); pass(3); CHECK(find("tt3") != NULL, "a series just added"); if (find("tt3")) CHECK(find("tt3")->ymd == 20270403, "%d", find("tt3")->ymd);
  /* an anime saved under its own number and kind */
  A[nA].has = "aio/meta/anime.series/mal:9"; A[nA++].body = body("{\"meta\":{\"id\":\"mal:9\",\"name\":\"Kagurabachi\",\"videos\":[{\"id\":\"mal:9:1\",\"season\":1,\"episode\":1,\"released\":\"%s\"},{\"id\":\"mal:9:0\",\"season\":0,\"episode\":1,\"released\":\"2027-01-20T00:00:00.000Z\"}]}}", day(90));
  save("mal:9", "anime.series", "Kagurabachi"); pass(4); const CalEnt *k = find("mal:9"); CHECK(k && !strcmp(k->type, "anime.series") && !strcmp(k->videoId, "mal:9:1") && k->s == 1, "an anime under its own number");
  /* the first addon has nothing: the next one; no season said */
  A[nA].has = "aio/meta/series/mal:8"; A[nA++].body = "{\"meta\":{}}"; A[nA].has = "kit/meta/series/mal:8"; A[nA++].body = body("{\"meta\":{\"id\":\"mal:8\",\"name\":\"Eight\",\"videos\":[{\"id\":\"mal:8:1\",\"episode\":1,\"released\":\"%s\"}]}}", day(9));
  save("mal:8", "series", "Eight"); pass(4); CHECK(find("mal:8") && find("mal:8")->s == 1, "from the second addon"); CHECK(find("mal:9") && find("tt1") && find("tt3"), "the others stay");
  /* a film kind and a title of nobody's */
  save("mal:7", "anime.movie", "Film"); save("zz:1", "series", "Nobody"); pass(4); CHECK(!find("mal:7") && !find("zz:1"), "no films, no unknown ones"); before = asked; pass(10); CHECK(asked == before, "at rest (%d)", asked - before);
  { const CalEnt *l; int n = cal_entries(&l), twice = 0; for (int i = 1; i < n; i++) twice += !strcmp(l[i].videoId, l[i - 1].videoId); CHECK(n == 4 && !twice, "%d entries, %d twice", n, twice); }
  /* taken out of the Library */
  cJSON_DeleteItemFromObject(LIB, "mal:9"); libV++; pass(4); CHECK(!find("mal:9") && find("mal:8"), "gone with it");
  /* many at once: a few asked at a time, each once */
  for (int i = 0; i < 100; i++) { char id[16]; snprintf(id, sizeof id, "mal:1%03d", i); save(id, "anime", "Many"); } most = 0; before = asked; pass(200); CHECK(most <= 3, "%d at once", most); CHECK(asked - before <= 2 * MAXOWN + 4, "%d asked", asked - before); before = asked; pass(20); CHECK(asked == before, "then quiet");
  /* another person's Library, with nothing in it: nothing of the one before, and the next series asked about at once */
  cJSON_Delete(LIB); LIB = cJSON_CreateObject(); libV++; pass(4); { const CalEnt *l; CHECK(cal_entries(&l) == 0, "left behind: %d", cal_entries(&l)); } save("tt1", "series", "One"); pass(3); CHECK(find("tt1") != NULL, "then theirs");
  printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
