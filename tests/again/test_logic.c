/* tests/again: a series watched again with its marks kept (src/core/again.c), on the library's own code, taken from
   src/core/stremio.c by run.sh (build/again/library.h), with the real store */
#include "core/again.h"
#include "core/json.h"
#include "core/store.h"
#include "core/stremio.h"
#include "core/traktwatch.h"
#include <SDL2/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <zlib.h>
Uint32 SDL_GetTicks(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (Uint32)(t.tv_sec * 1000 + t.tv_nsec / 1000000); }
void plat_thread_background(int n) { (void)n; }
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
/* ---- the library's surroundings ---- */
static cJSON *LIB, *META; static unsigned libVer, metaVer, metaUse; static struct { cJSON *meta; unsigned use; } metaMem[1];
static void set_bool(cJSON *o, const char *k, int v) { cJSON_DeleteItemFromObjectCaseSensitive(o, k); cJSON_AddBoolToObject(o, k, v); }
cJSON *lib_get(const char *id) { return cJSON_GetObjectItemCaseSensitive(LIB, id); } static void lib_store(cJSON *l, int p) { (void)l; (void)p; libVer++; } void lib_save(cJSON *l) { lib_store(l, 1); }
cJSON *lib_new_item(const Item *it) { cJSON *o = cJSON_Parse("{\"state\":{}}"); cJSON_AddStringToObject(o, "_id", it->id); cJSON_AddItemToObject(LIB, it->id, o); return o; }
static int meta_slot(const char *t, const char *id) { (void)t; (void)id; return META ? 0 : -1; } cJSON *sb_meta_cached(const char *t, const char *id) { (void)t; (void)id; return META; }
static void meta_ck(char *o, size_t c, const char *k) { snprintf(o, c, "%s", k); }
static int trOn, trTold; int tw_on(void) { return trOn; } unsigned tw_ver(void) { return 1; } int tw_movie(const char *id) { (void)id; return 0; } int tw_show_known(const char *id) { (void)id; return trOn; } int tw_ep(const char *id, int s, int e) { (void)id; return s == 1 && e == 1; } void tw_mark_movie(const char *id, int on) { (void)id; (void)on; } void tw_mark_eps(const char *id, const int *se, int n, int on) { (void)id; (void)se; (void)n; (void)on; trTold++; }
#include "library.h"
static const cJSON *videos_cached(const char *id, cJSON **own) { (void)id; *own = NULL; return js_arr(META, "videos"); }

/* ---- a series watched again ---- */
static const cJSON *vs(void) { return js_arr(META, "videos"); }
static const char *marks(void) { static char b[40]; static int f[WATCH_MAX]; lib_ep_watched_map(lib_get("tt9"), vs(), f); int n = cJSON_GetArraySize(vs()); for (int i = 0; i < n; i++) b[i] = f[i] ? '1' : '0'; b[n] = 0; return b; }
static const char *known(void) { static char b[40]; static int f[WATCH_MAX]; lib_ep_known_map(lib_get("tt9"), vs(), f); int n = cJSON_GetArraySize(vs()); for (int i = 0; i < n; i++) b[i] = f[i] ? '1' : '0'; b[n] = 0; return b; }
static const char *place(void) { const cJSON *s = js_obj(lib_get("tt9"), "state"); return js_num(s, "timeOffset", 0) > 0 ? js_str(s, "video_id", "") : "-"; }
static Item ser(const char *vid) { Item i; memset(&i, 0, sizeof i); snprintf(i.id, sizeof i.id, "tt9"); snprintf(i.type, sizeof i.type, "series"); snprintf(i.videoId, sizeof i.videoId, "%s", vid); return i; }
static int seen(const char *vid) { Item i = ser(vid); lib_episode_watched(&i, vs()); return lib_again_seen("tt9", vs(), vid); } /* (as the player does at the credits) */
static void t_again(void) {
  LIB = cJSON_CreateObject(); META = cJSON_Parse("{\"videos\":[{\"id\":\"tt9:0:1\",\"season\":0,\"episode\":1,\"released\":\"2010-01-01T00:00:00.000Z\"},{\"id\":\"tt9:1:1\",\"season\":1,\"episode\":1,\"released\":\"2010-01-01T00:00:00.000Z\"},{\"id\":\"tt9:1:2\",\"season\":1,\"episode\":2,\"released\":\"2010-01-02T00:00:00.000Z\"},{\"id\":\"tt9:2:1\",\"season\":2,\"episode\":1,\"released\":\"2011-01-01T00:00:00.000Z\"},{\"id\":\"tt9:2:2\",\"season\":2,\"episode\":2,\"released\":\"2011-01-02T00:00:00.000Z\"},{\"id\":\"tt9:3:1\",\"season\":3,\"episode\":1,\"released\":\"2999-01-01T00:00:00.000Z\"}]}"); metaMem[0].meta = META;
  Item show = ser(""); char vid[80]; CHECK(!lib_again_can(&show, vs()), "never seen"); seen("tt9:1:1"); CHECK(!lib_again_can(&show, vs()) && !strcmp(place(), "tt9:1:2"), "its first season not whole: %s", place()); seen("tt9:1:2"); CHECK(lib_again_can(&show, vs()) && !strcmp(place(), "tt9:2:1") && !strcmp(marks(), "011000"), "can: %s %s", place(), marks());
  lib_set_progress("tt9", NULL, "tt9:2:1", 600000, 3000000, 1); CHECK(lib_again_start(&show, vs(), vid, sizeof vid) && !strcmp(vid, "tt9:1:1") && again_on("tt9") && !lib_again_can(&show, vs()), "started at %s", vid); CHECK(!strcmp(marks(), "000000") && !strcmp(known(), "011000") && !strcmp(place(), "tt9:1:1"), "%s %s %s", marks(), known(), place());
  CHECK(!seen("tt9:1:1") && !strcmp(marks(), "010000") && !strcmp(known(), "011000") && !strcmp(place(), "tt9:1:2"), "one seen: %s %s %s", marks(), known(), place()); lib_again_stop("tt9"); CHECK(!again_on("tt9") && !strcmp(marks(), "011000") && !strcmp(place(), "tt9:2:1") && js_num(js_obj(lib_get("tt9"), "state"), "timeOffset", 0) == 600000, "stopped: where it was: %s %s", marks(), place());
  seen("tt9:2:1"); seen("tt9:2:2"); CHECK(lib_item_watched(&show) && !strcmp(place(), "-"), "all seen"); lib_again_start(&show, vs(), vid, sizeof vid); CHECK(lib_item_watched(&show) && !strcmp(place(), "tt9:1:1"), "its badge stays");
  Item e = ser("tt9:2:1"); trOn = 1; trTold = 0; CHECK(!strcmp(marks(), "000000"), "Trakt's marks are not this time's: %s", marks()); lib_toggle_watched(&e, vs()); CHECK(!strcmp(marks(), "011100") && !strcmp(known(), "011110") && !strcmp(place(), "tt9:2:2") && !trTold, "by hand: %s %s %s %d", marks(), known(), place(), trTold); CHECK(lib_is_marked_watched(&e), "it says so");
  e = ser("tt9:1:2"); lib_toggle_watched(&e, vs()); CHECK(!strcmp(marks(), "010000") && !strcmp(known(), "011110") && !strcmp(place(), "tt9:1:2") && !lib_is_marked_watched(&e), "and off: %s %s %s", marks(), known(), place()); trOn = 0;
  Item sp = ser("tt9:0:1"); lib_toggle_watched(&sp, vs()); CHECK(!strcmp(known(), "111110") && marks()[0] == '1' && !strcmp(place(), "tt9:1:2"), "a special: its own mark: %s", known()); again_mark("tt9", vs(), "nope", 1); CHECK(!strcmp(marks(), "110000"), "an episode nobody knows");
  CHECK(!seen("tt9:1:2") && !seen("tt9:2:1") && seen("tt9:2:2") && !again_on("tt9") && !strcmp(marks(), "111110") && !strcmp(place(), "-"), "to the last one out: over: %s %s", marks(), place()); CHECK(!store_node("again"), "nothing left of it");
  lib_again_start(&show, vs(), vid, sizeof vid); show = ser("tt9"); lib_set_watched(&show, vs(), 0); CHECK(!again_on("tt9") && !strcmp(known(), "000000") && !strcmp(place(), "-"), "the whole show by hand: over: %s", known());
  for (int i = 0; i < AGAIN_MAX + 5; i++) { char id[12]; snprintf(id, sizeof id, "tt%d", 100 + i); again_start(id, NULL); } CHECK(!again_on("tt100") && again_on("tt144") && cJSON_GetArraySize(store_node("again")) == AGAIN_MAX, "the oldest go"); CHECK(store_is_person_key("again"), "whose they are");
  cJSON *k = cJSON_Parse("[{\"id\":\"k:1\",\"number\":1},{\"id\":\"k:2\",\"number\":2},{\"id\":\"k:3\"}]"); int f[3] = { 1, 1, 1 }; again_start("k", NULL); again_mark("k", k, "k:2", 1); CHECK(again_map("k", k, f, 3) && f[0] && f[1] && !f[2], "without seasons"); CHECK(!strcmp(js_str(again_first(k, 1e12), "id", ""), "k:1") && again_last(k, "k:3", 1e12) && !again_last(k, "k:1", 1e12), "its ends"); again_mark("k", k, "k:1", 0); f[0] = 1; again_map("k", k, f, 3); CHECK(!f[0], "none"); CHECK(!again_first(NULL, 1) && !again_map("zz", k, f, 3) && !again_stop("zz", NULL), "nothing there"); cJSON_Delete(k); cJSON_Delete(LIB); cJSON_Delete(META); }
int main(void) { static char d[] = "/tmp/sb_again_XXXXXX"; store_init(mkdtemp(d)); t_again(); printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
