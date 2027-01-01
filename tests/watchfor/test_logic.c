/* tests/watchfor: a film waited for (src/core/watchfor.c), with the real store: which films are offered, which sources are
   good, when they are asked for, and that it is said once */
#include "core/watchfor.h"
#include "core/json.h"
#include "core/store.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static int pgY; static cJSON pgObj; cJSON *sb_meta_cached(const char *t, const char *id) { (void)t; (void)id; return pgY ? &pgObj : NULL; } void sb_meta_line(const cJSON *m, char *o, size_t c) { (void)m; snprintf(o, c, "%d", pgY); } /* a title's page, when it is here */
Uint32 SDL_GetTicks(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (Uint32)(t.tv_sec * 1000 + t.tv_nsec / 1000000); }
void plat_thread_background(int n) { (void)n; }
static const char *seen = ""; int lib_item_watched(const Item *it) { return *seen && strstr(seen, it->id) != NULL; }
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
static void (*part)(StreamGroup *, int, void *); static void (*done)(int, void *); static void *sud; static int probes; static char probed[40];
static void S(Stream *s, const char *t) { memset(s, 0, sizeof *s); snprintf(s->title, sizeof s->title, "%s", t); }
static void hand(Stream *s, void *ud) { StreamGroup g; memset(&g, 0, sizeof g); g.n = 2; g.items = malloc(2 * sizeof *s); memcpy(g.items, s, 2 * sizeof *s); part(&g, 0, ud); } /* (given away, as the app does) */
static int changedN, toldN; static void changed(void) { changedN++; } static void tell(const Item *f) { toldN += !strcmp(f->name, "Un film") && !strcmp(f->id, "tt9") && !strcmp(f->type, "movie"); }
unsigned sb_streams(const char *, const char *, StreamPartCb, StreamDoneCb, void *);
static void t_watch(void) {
  Stream *s = calloc(4, sizeof *s); static const struct { const char *t; int ok; } N[] = { { "Film.2027.1080p.WEB-DL.H264", 1 }, { "Film 2160p BluRay REMUX", 1 }, { "Film.2026.720p.WEBRip", 1 }, { "Film 2027 1080p HDTS", 0 }, { "Film.1080p.TELESYNC.x264", 0 }, { "Film.2027.CAM.1080p.WEB", 0 }, { "Film 1080p", 0 }, { "Film WEB-DL", 0 }, { "Camelot 1080p BluRay", 1 }, { "", 0 } }; for (size_t i = 0; i < sizeof N / sizeof *N; i++) { S(s, N[i].t); CHECK(watchfor_good(s) == N[i].ok, "%s", N[i].t); }
  time_t t = time(NULL); struct tm m; localtime_r(&t, &m); int y = m.tm_year + 1900; Item it; memset(&it, 0, sizeof it); snprintf(it.id, sizeof it.id, "tt9"); snprintf(it.type, sizeof it.type, "movie"); snprintf(it.name, sizeof it.name, "Un film"); snprintf(it.metaLine, sizeof it.metaLine, "%d", y);
  CHECK(watchfor_offer(&it), "this year's"); snprintf(it.metaLine, sizeof it.metaLine, "%d", y - 2); CHECK(!watchfor_offer(&it), "an old one"); it.metaLine[0] = 0; CHECK(!watchfor_offer(&it), "no year, no page"); pgY = y - 9; CHECK(!watchfor_offer(&it), "old, its page says"); pgY = y; CHECK(watchfor_offer(&it), "this year's, its page says"); seen = "tt9"; CHECK(!watchfor_offer(&it), "watched"); seen = ""; snprintf(it.type, sizeof it.type, "series"); CHECK(!watchfor_offer(&it), "a series"); snprintf(it.type, sizeof it.type, "movie");
  double now = 1e9; CHECK(watchfor_toggle(&it) == 1 && watchfor_has("tt9") && watchfor_offer(&it), "waited for"); ItemList l; CHECK(!watchfor_items(&l), "not yet"); watchfor_tick(now, 0, changed, tell); CHECK(!probes, "in use: nothing asked"); watchfor_tick(now += 10, 1, changed, tell); CHECK(probes == 1 && !strcmp(probed, "tt9"), "asked"); watchfor_tick(now += 10, 1, changed, tell); CHECK(probes == 1, "once at a time");
  S(&s[0], "Film 1080p HDCAM"); S(&s[1], "Film 1080p WEB-DL"); hand(s, sud); done(1, sud); watchfor_tick(now += 1, 0, changed, tell); CHECK(!toldN && !changedN && !watchfor_items(&l), "one good source is not enough"); watchfor_tick(now += 3600, 1, changed, tell); CHECK(probes == 1, "not before six hours"); watchfor_tick(now += 6 * 3600, 1, changed, tell); CHECK(probes == 2, "then again");
  void *old = sud; S(&s[0], "Film 2160p WEB-DL"); hand(s, (char *)old + 7); CHECK(1, "another search's"); watchfor_tick(now += 1, 1, changed, tell); CHECK(!toldN, "does not count"); hand(s, sud); watchfor_tick(now += 1, 0, changed, tell); CHECK(toldN == 1 && changedN == 1 && watchfor_items(&l) == 1 && !strcmp(l.items[0].name, "Un film"), "it can be watched"); free(l.items); watchfor_tick(now += 9e5, 1, changed, tell); CHECK(probes == 2, "never asked again");
  seen = "tt9"; CHECK(!watchfor_items(&l), "watched: off the row"); watchfor_tick(now += 10, 1, changed, tell); CHECK(!watchfor_has("tt9") && changedN == 2, "and no longer kept"); seen = "";
  for (int i = 0; i < WATCHFOR_MAX; i++) { snprintf(it.id, sizeof it.id, "tt1%d", i); CHECK(watchfor_toggle(&it) == 1, "many"); } snprintf(it.id, sizeof it.id, "tt2"); CHECK(watchfor_toggle(&it) == -1, "too many"); watchfor_tick(now += 10, 1, changed, tell); CHECK(probes == 3, "one of them"); snprintf(it.id, sizeof it.id, "%s", probed); CHECK(!watchfor_toggle(&it), "no longer"); hand(s, sud); done(2, sud); watchfor_tick(now += 1, 1, changed, tell); CHECK(toldN == 1, "taken away meanwhile"); store_remove("watchFor"); free(s); }
unsigned sb_streams(const char *t, const char *id, StreamPartCb p, StreamDoneCb d, void *ud) { (void)t; probes++; snprintf(probed, sizeof probed, "%s", id); part = p; done = d; sud = ud; return 1; }
int main(void) {
  const char *dir = "/tmp/sb_watchfor_test"; char cmd[200]; snprintf(cmd, sizeof cmd, "rm -rf %s && mkdir -p %s", dir, dir); if (system(cmd)) {} store_init(dir);
  t_watch(); printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
