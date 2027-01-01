/* tests/newsince: Home's row of what came out while away (src/core/newsince.c): visits and gaps, the episodes that count,
   the two sources of dates, a card dismissed */
#include <time.h>
static double NOW; static time_t fake(time_t *t) { if (t) *t = (time_t)NOW; return (time_t)NOW; }
#define time fake
#include "core/newsince.c"
#undef time
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
static cJSON *S; cJSON *store_node(const char *k) { return cJSON_GetObjectItemCaseSensitive(S, k); } void store_set_node(const char *k, cJSON *v) { if (store_node(k) == v) return; cJSON_DeleteItemFromObjectCaseSensitive(S, k); cJSON_AddItemToObject(S, k, v); }
static const char *me = "main"; const char *profiles_active(void) { return me; } int sb_signed_in(void) { return 1; } static double ticks; unsigned SDL_GetTicks(void) { return (unsigned)(ticks * 1000); }
const char *T(const char *k) { return k; } const char *T1(const char *k, const char *n, const char *v) { (void)n; (void)v; return k; } const char *T2(const char *k, const char *n, const char *v, const char *n2, const char *v2) { (void)n; (void)v; (void)n2; (void)v2; return k; } const char *i18n_lang(void) { return "en"; }
void sb_fmt_time(int a, int b, char *o, size_t c) { (void)a; (void)b; snprintf(o, c, "-"); }
int notify_follows(const cJSON *l) { return !js_bool(l, "removed", 0); }
static CalEnt C[4]; static int nC, starts, calTicks; static unsigned cv; void cal_start(void) { starts++; } void cal_tick(void) { calTicks++; } int cal_entries(const CalEnt **o) { *o = C; return nC; } unsigned cal_version(void) { return cv; }
static int changes; static void changed(void) { changes++; }
#define DAY 86400.0
static const char *iso(double t) { static char b[4][40]; static int i; i = (i + 1) & 3; time_t x = (time_t)t; struct tm g; gmtime_r(&x, &g); strftime(b[i], sizeof b[i], "%Y-%m-%dT%H:%M:%S.000Z", &g); return b[i]; }
static void series(const char *id, double watched, int removed) { cJSON *l = store_node("lib"), *o = cJSON_CreateObject(), *s = cJSON_CreateObject(); cJSON_AddStringToObject(o, "_id", id); cJSON_AddStringToObject(o, "name", id); if (removed) cJSON_AddBoolToObject(o, "removed", 1); if (watched) cJSON_AddStringToObject(s, "lastWatched", iso(watched)); cJSON_AddItemToObject(o, "state", s); cJSON_AddItemToObject(l, id, o); }
static void ep(const char *id, int s, int e, double r) { cJSON *a = cJSON_GetObjectItem(store_node("notifs"), "eps"), *l = cJSON_GetObjectItem(a, id), *o = cJSON_CreateObject(); if (!l) cJSON_AddItemToObject(a, id, l = cJSON_CreateArray()); char v[60]; snprintf(v, sizeof v, "%s:%d:%d", id, s, e); cJSON_AddStringToObject(o, "id", v); cJSON_AddNumberToObject(o, "r", r); cJSON_AddNumberToObject(o, "s", s); cJSON_AddNumberToObject(o, "e", e); cJSON_AddItemToArray(l, o); }
static const char *row(void) { static char b[400]; ItemList l; int n = since_items(&l); b[0] = 0; for (int i = 0; i < n; i++) { char o[90]; snprintf(o, sizeof o, "%s%s x%d", i ? ", " : "", l.items[i].videoId, l.items[i].newEp); strcat(b, o); } free(l.items); return b; }
#define ROW(want) do { const char *g = row(); CHECK(!strcmp(g, want), "\"%s\", not \"%s\"", g, want); } while (0)
static void hours(double h) { NOW += h * 3600; ticks += h * 3600; since_tick(changed); }
int main(void) {
  S = cJSON_CreateObject(); NOW = 1798740000; ticks = 100;
  /* visits: the first ever a week back; one that goes on; a gap */
  since_tick(changed); CHECK(since_when(NOW) == NOW - 7 * DAY, "the first time: a week"); double t0 = NOW; for (int i = 0; i < 20; i++) hours(0.1); CHECK(since_when(NOW) == t0 - 7 * DAY, "the same visit");
  double left = NOW; NOW += 3 * 3600; ticks = 5; who[0] = 0; since_tick(changed); CHECK(since_when(NOW) == t0 - 7 * DAY, "back within hours: the same visit"); left = NOW;
  NOW += 10 * DAY; ticks = 5; who[0] = 0; since_tick(changed); CHECK(since_when(NOW) == left, "ten days away"); left = NOW; NOW += 20 * 3600; who[0] = 0; since_tick(changed); CHECK(since_when(NOW) == NOW - 3 * DAY, "every day here: three days back"); NOW += 200 * DAY; who[0] = 0; since_tick(changed); CHECK(since_when(NOW) == NOW - 60 * DAY, "half a year: two months at most");
  /* the Calendar's dates once a visit, and no longer than a minute */
  ticks = 1000; me = "anna"; starts = calTicks = 0; since_tick(changed); CHECK(!starts, "not at once"); for (int i = 0; i < 1200; i++) { ticks += 0.1; if (i == 200) cv++; since_tick(changed); } CHECK(starts == 1 && calTicks > 400 && calTicks < 700, "%d starts, %d steps", starts, calTicks); CHECK(changes == 1, "said %d times", changes);
  /* what counts */
  store_set_node("visit", cJSON_Parse("{}")); { cJSON *v = cJSON_CreateObject(); cJSON_AddNumberToObject(v, "last", NOW); cJSON_AddNumberToObject(v, "since", NOW - 10 * DAY); store_set_node("visit", v); }
  store_set_node("lib", cJSON_CreateObject()); store_set_node("notifs", cJSON_Parse("{\"eps\":{}}")); ROW("");
  series("tt1", NOW - 30 * DAY, 0); ep("tt1", 2, 3, NOW - 12 * DAY); ep("tt1", 2, 5, NOW - 2 * DAY); ep("tt1", 2, 4, NOW - 9 * DAY); ep("tt1", 2, 6, NOW + DAY); ep("tt1", 0, 1, NOW - DAY); ROW("tt1:2:4 x2"); /* since then, in any order, out already, no specials */
  series("tt2", NOW - DAY, 0); ep("tt2", 1, 8, NOW - 2 * DAY); ROW("tt1:2:4 x2"); ep("tt2", 1, 9, NOW - 3600); ROW("tt2:1:9 x1, tt1:2:4 x2"); /* watched since: not that one; the newest first */
  series("tt3", 0, 0); ep("tt3", 1, 1, NOW - 5 * DAY); series("tt4", 0, 1); ep("tt4", 1, 1, NOW - DAY); ROW("tt2:1:9 x1, tt1:2:4 x2, tt3:1:1 x1"); /* never watched: followed all the same; taken out of the Library: no */
  /* an anime under its own number: the Calendar's */
  series("kitsu:1", 0, 0); nC = 4; for (int i = 0; i < 4; i++) { snprintf(C[i].id, sizeof C[i].id, "kitsu:1"); snprintf(C[i].videoId, sizeof C[i].videoId, "kitsu:1:%d", i + 1); C[i].kind = i == 3 ? CAL_FILM : CAL_EP; C[i].s = 1; C[i].e = i + 1; C[i].at = NOW + (i - 1.5) * 4 * DAY + 3600; C[i].air = AIR_AT; } ROW("tt2:1:9 x1, kitsu:1:1 x2, tt1:2:4 x2, tt3:1:1 x1");
  snprintf(C[0].id, sizeof C[0].id, "tt3"); C[0].at = NOW - 60; ROW("tt2:1:9 x1, kitsu:1:2 x1, tt1:2:4 x2, tt3:1:1 x1"); /* (the catalogs' own dates first) */ nC = 0;
  { ItemList l; since_items(&l); since_dismiss(&l.items[1]); free(l.items); } ROW("tt2:1:9 x1, tt3:1:1 x1"); ep("tt1", 2, 7, NOW - 60); ROW("tt1:2:4 x3, tt2:1:9 x1, tt3:1:1 x1"); /* dismissed, until a newer one */
  cJSON_Delete(S); printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
