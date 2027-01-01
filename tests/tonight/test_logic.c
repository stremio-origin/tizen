/* tests/tonight: a night in a row (src/core/tonight.c), with the real store: what goes into the list, in which order, the
   hour each starts, and what comes after the one that plays */
#include "core/app.h"
#include "core/best.h"
#include "core/json.h"
#include "core/store.h"
#include "core/tonight.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
Uint32 SDL_GetTicks(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (Uint32)(t.tv_sec * 1000 + t.tv_nsec / 1000000); }
void plat_thread_background(int n) { (void)n; }
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
int best_dur(const cJSON *m, const char *t) { (void)t; return atoi(js_str(m, "runtime", "0")); }
void app_fmt_hm(int h, int m, char *o, size_t c) { snprintf(o, c, "%02d:%02d", h, m); }
/* the details kept, by id */
static struct { char id[40]; cJSON *m; } MT[12]; static int nmt, askedMeta; cJSON *sb_meta_cached(const char *type, const char *id) { (void)type; for (int i = 0; i < nmt; i++) if (!strcmp(MT[i].id, id)) return MT[i].m; return NULL; }
static void meta(const char *id, const char *js) { cJSON *j = cJSON_Parse(js); CHECK(j, "test's own: %s", js); snprintf(MT[nmt].id, 40, "%s", id); MT[nmt++].m = j; }
void sb_meta(const char *t, const char *id, void (*cb)(cJSON *, void *), void *ud) { (void)t; (void)id; (void)cb; (void)ud; ++askedMeta; }
static CwInfo CI; static char ciOf[40]; int lib_cw_info(const Item *it, CwInfo *o) { if (strcmp(it->id, ciOf)) return 0; *o = CI; return 1; }
static int seenN; cJSON *lib_get(const char *id) { (void)id; return NULL; } void lib_ep_watched_map(const cJSON *l, const cJSON *v, int *f) { (void)l; int n = cJSON_GetArraySize(v); for (int i = 0; i < n; i++) { const cJSON *e = cJSON_GetArrayItem(v, i); f[i] = js_num(e, "season", 0) == 1 && js_num(e, "episode", 0) <= seenN; } }
void itemlist_clear(ItemList *l) { free(l->items); memset(l, 0, sizeof *l); }
static Item it_(const char *type, const char *id, const char *name) { Item i; memset(&i, 0, sizeof i); snprintf(i.type, sizeof i.type, "%s", type); snprintf(i.id, sizeof i.id, "%s", id); snprintf(i.name, sizeof i.name, "%s", name); return i; }
static const char *order(void) { static char b[400]; b[0] = 0; for (int i = 0; i < tonight_n(); i++) { NightItem x; tonight_at(i, &x); if (i) strcat(b, ","); strcat(b, x.vid[0] ? x.vid : "?"); } return b; }
static void t_night(void) {
  Item a = it_("movie", "tt100", "Heat"), b = it_("movie", "tt300", "Un film"), s = it_("series", "tt200", "Una serie"), u = it_("series", "tt400", "Non ancora nota"); NightItem x; CHECK(!tonight_n() && !tonight_after("tt100", "tt100", &x), "none"); cJSON_AddStringToObject(MT[0].m, "runtime", "170"); cJSON_AddStringToObject(MT[1].m, "runtime", "50");
  CHECK(tonight_add(&a) == 0 && tonight_add(&a) == 0 && tonight_n() == 1, "once"); seenN = 1; CHECK(tonight_add(&s) == 1 && !strcmp(order(), "tt100,tt200:1:2"), "the episode they are at: %s", order()); CHECK(tonight_add(&s) == 2 && !strcmp(order(), "tt100,tt200:1:2,tt200:2:1"), "held again, the next: %s", order());
  tonight_at(1, &x); CHECK(x.min == 50 && !strcmp(x.se, "S1 \xc2\xb7 E2"), "%d %s", x.min, x.se); Item e = s; e.ep = 1; snprintf(e.videoId, sizeof e.videoId, "tt200:2:2"); CHECK(tonight_add(&e) == 3, "an episode held"); CHECK(tonight_add(&s) == -1 && tonight_n() == 4, "nothing left of it: %s", order());
  CHECK(tonight_after("tt100", "tt100", &x) && !strcmp(x.vid, "tt200:1:2"), "the next"); CHECK(tonight_after("tt200", "tt200:2:2", &x) && !strcmp(x.vid, "tt100"), "out of turn: the first of the others"); CHECK(!tonight_after("tt200", "tt200:9:9", &x), "not in it");
  time_t now = 1000000; CHECK(tonight_start(0, now) == now && tonight_start(1, now) == now + 170 * 60 && tonight_start(4, now) == now + 320 * 60, "the hours"); CHECK(tonight_end_after("tt200", "tt200:1:2", now) == now + 270 * 60, "the end, one playing"); snprintf(ciOf, sizeof ciOf, "tt100"); snprintf(CI.vid, sizeof CI.vid, "tt100"); CI.pct = 0.5f; CI.leftMin = 80; CHECK(tonight_minutes(0) == 80, "left halfway"); ciOf[0] = 0;
  tonight_move(0, 2); CHECK(!strcmp(order(), "tt200:1:2,tt200:2:1,tt100,tt200:2:2"), "%s", order()); tonight_move(2, 0); tonight_move(0, 3); CHECK(!strcmp(order(), "tt200:1:2,tt200:2:1,tt200:2:2,tt100"), "%s", order()); tonight_move(0, 9); tonight_seen("tt200", "tt200:2:1"); tonight_seen("tt200", "nope"); CHECK(!strcmp(order(), "tt200:1:2,tt200:2:2,tt100"), "%s", order());
  ItemList l; CHECK(tonight_items(&l) == 2 && l.items[0].night && !strcmp(l.items[0].videoId, "tt200:1:2") && !l.items[1].videoId[0], "Home's row: a series once"); itemlist_clear(&l); CHECK(tonight_has("tt200") && !tonight_has("tt300"), "has");
  askedMeta = 0; CHECK(tonight_add(&u) == 3 && tonight_add(&b) == 4, "not known yet"); CHECK(!tonight_after("tt100", "tt100", &x), "no episode yet: not that one"); CHECK(!tonight_tick(100) && askedMeta == 2, "asked: %d", askedMeta); tonight_tick(101); CHECK(askedMeta == 2, "once"); CHECK(tonight_minutes(3) == 45 && tonight_minutes(4) == 110, "a usual length");
  meta("tt400", "{\"runtime\":\"30\",\"videos\":[{\"id\":\"tt400:1:3\",\"season\":1,\"episode\":3},{\"id\":\"tt400:1:2\",\"season\":1,\"episode\":2},{\"id\":\"tt400:0:1\",\"season\":0,\"episode\":1},{\"id\":\"tt400:1:4\",\"season\":1,\"episode\":4,\"released\":\"2999-01-01\"}]}"); CHECK(tonight_tick(102) == 1 && tonight_after("tt100", "tt100", &x) && !strcmp(x.vid, "tt400:1:2") && x.min == 30, "then known: %s", order());
  meta("tt300", "{\"runtime\":\"95\"}"); CHECK(tonight_tick(103) == 1 && tonight_minutes(4) == 95 && !tonight_tick(104), "and the film"); for (int i = 0; i < 6; i++) { char id[12]; snprintf(id, sizeof id, "tt9%d", i); Item z = it_("movie", id, id); tonight_add(&z); } CHECK(tonight_n() == TONIGHT_MAX && tonight_add(&a) == 2, "full, one in it already");
  CHECK(store_is_person_key("tonight") && !store_is_person_pref("tonight"), "each person's own"); while (tonight_n()) tonight_remove(0); CHECK(!tonight_items(&l), "empty"); tonight_remove(0);
  meta("tt500", "{\"videos\":[{\"id\":\"tt500:1:1\",\"season\":1,\"episode\":1}]}"); Item v = it_("series", "tt500", "Vista"); CHECK(tonight_add(&v) == -1 && !tonight_n(), "all seen"); }
int main(void) { static char d[] = "/tmp/sb_tonight_XXXXXX"; store_init(mkdtemp(d));
  meta("tt100", "{\"name\":\"Heat\",\"year\":\"1995\",\"releaseInfo\":\"1995\"}");
  meta("tt200", "{\"name\":\"Una serie\",\"releaseInfo\":\"2019-\",\"videos\":[{\"id\":\"tt200:1:1\",\"season\":1,\"episode\":1},{\"id\":\"tt200:1:2\",\"season\":1,\"episode\":2},{\"id\":\"tt200:2:1\",\"season\":2,\"episode\":1},{\"id\":\"tt200:2:2\",\"season\":2,\"episode\":2}]}");
  t_night(); for (int i = 0; i < nmt; i++) cJSON_Delete(MT[i].m); printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
