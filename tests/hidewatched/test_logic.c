/* tests/hidewatched: what "Hide what you have watched" takes out of a row (src/core/hidewatched.c), with the real store: films,
   series seen to the end whose page comes later, Not for me's, and that it comes to rest */
#include "core/hidewatched.h"
#include "core/store.h"
#include "cJSON.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
Uint32 SDL_GetTicks(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (Uint32)(t.tv_sec * 1000 + t.tv_nsec / 1000000); }
void plat_thread_background(int n) { (void)n; }
static const char *seen = "", *no = ""; int lib_item_watched(const Item *it) { return *seen && strstr(seen, it->id) != NULL; }
/* the pages of series, for what hides the ones seen to the end: `begun` have marks, `ended` every episode of theirs */
static const char *begun = "", *ended = ""; static int asks; static cJSON *aPage; static void (*late)(cJSON *, void *); static void *lateUd; static char lateId[SB_ID]; static int hold;
cJSON *lib_get(const char *id) { static cJSON *l; cJSON_Delete(l); l = NULL; if (*begun && strstr(begun, id)) { l = cJSON_CreateObject(); cJSON *s = cJSON_AddObjectToObject(l, "state"); cJSON_AddStringToObject(l, "_id", id); cJSON_AddStringToObject(s, "watched", begun); } return l; }
int lib_series_watched(const cJSON *l, const cJSON *v) { (void)v; const cJSON *i = cJSON_GetObjectItem(l, "_id"); return i && *ended && strstr(ended, i->valuestring) != NULL; }
cJSON *sb_meta_cached(const char *t, const char *id) { (void)t; (void)id; return NULL; }
void sb_meta(const char *t, const char *id, void (*cb)(cJSON *, void *), void *ud) { (void)t; asks++; if (!aPage) aPage = cJSON_CreateObject(); if (hold) { late = cb; lateUd = ud; snprintf(lateId, sizeof lateId, "%s", id); return; } cb(aPage, ud); }
int tw_show_known(const char *id) { (void)id; return 0; } unsigned tw_ver(void) { return 1; }
static int redone; static void redo(void) { redone++; }
int taste_hide_list(ItemList *l) { int k = 0, n = l->n; for (int i = 0; i < n; i++) if (strcmp(l->items[i].id, no)) l->items[k++] = l->items[i]; l->n = k; return n - k; }
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
static Item film(const char *id, const char *name) { Item it; memset(&it, 0, sizeof it); snprintf(it.id, sizeof it.id, "%s", id); snprintf(it.type, sizeof it.type, "movie"); snprintf(it.name, sizeof it.name, "%s", name); snprintf(it.poster, sizeof it.poster, "p/%s", id); it.cw = 1; it.progress = 0.5f; return it; }
void itemlist_clear(ItemList *l) { free(l->items); memset(l, 0, sizeof *l); }
static ItemList three(void) { ItemList l; memset(&l, 0, sizeof l); l.items = calloc(4, sizeof(Item)); for (int i = 0; i < 4; i++) { char b[8]; snprintf(b, sizeof b, "tt%d", i + 1); l.items[i] = film(b, b); } snprintf(l.items[2].type, 16, "series"); snprintf(l.items[3].type, 16, "tv"); l.n = 4; return l; }
static void t_hide(void) {
  seen = "tt1 tt3 tt4"; ItemList l = three(); CHECK(!hide_watched_on() && !hide_row(&l) && l.n == 4, "off until turned on"); store_set("hideWatched", "true"); CHECK(hide_row(&l) == 2 && l.n == 2 && !strcmp(l.items[0].id, "tt2") && !strcmp(l.items[1].id, "tt4"), "a film and a series gone, a channel stays"); itemlist_clear(&l);
  l = three(); no = "tt2"; CHECK(hide_row(&l) == 3 && l.n == 1, "with Not for me's"); itemlist_clear(&l); seen = ""; no = ""; l = three(); CHECK(!hide_row(&l) && l.n == 4, "nothing seen"); itemlist_clear(&l); memset(&l, 0, sizeof l); CHECK(!hide_watched(&l) && !hide_watched(NULL), "an empty row");
  /* a series seen to the end whose page comes after the row */
  begun = "tt3"; ended = "tt3"; asks = redone = 0; l = three(); CHECK(!hide_watched(&l) && l.n == 4, "its page not here: it stays for now"); hide_tick(1, redo); CHECK(asks == 1 && redone == 1, "its page asked for, the rows again (%d %d)", asks, redone);
  CHECK(hide_watched(&l) == 1 && l.n == 3 && !strcmp(l.items[2].id, "tt4"), "and it goes"); itemlist_clear(&l); hide_tick(2, redo); l = three(); CHECK(hide_watched(&l) == 1, "at once the next time"); itemlist_clear(&l); hide_tick(3, redo); CHECK(asks == 1 && redone == 1, "nothing asked twice");
  begun = "tt3 more"; ended = ""; l = three(); CHECK(!hide_watched(&l), "its marks changed: it is back until its page says"); hide_tick(4, redo); CHECK(asks == 2 && redone == 1 && !hide_watched(&l), "not all seen: it stays, the rows left alone"); itemlist_clear(&l);
  begun = "tt3 again"; ended = "tt3"; hold = 1; l = three(); hide_watched(&l); hide_tick(5, redo); CHECK(asks == 3 && redone == 1, "waiting"); begun = "tt3 other"; hide_watched(&l); late(aPage, lateUd); CHECK(!hide_watched(&l), "an answer for marks of before says nothing"); hold = 0; hide_tick(6, redo); CHECK(redone == 2 && hide_watched(&l) == 1, "asked again"); itemlist_clear(&l);
  begun = ended = ""; l = three(); CHECK(!hide_watched(&l) && asks == 4, "never begun: never asked"); itemlist_clear(&l);
  { static char all[4096]; all[0] = 0; ItemList b; for (int i = 0; i < 130; i++) snprintf(all + strlen(all), sizeof all - strlen(all), "s%03d ", i); begun = ended = all; asks = redone = 0; double t = 10; /* more of them than are kept: it comes to rest */
    for (int turn = 0; turn < 4; turn++) { memset(&b, 0, sizeof b); b.items = calloc(130, sizeof(Item)); for (int i = 0; i < 130; i++) { char id[8]; snprintf(id, sizeof id, "s%03d", i); b.items[i] = film(id, id); snprintf(b.items[i].type, 16, "series"); } b.n = 130; hide_watched(&b); for (int q = 0; q < 80; q++) hide_tick(t += 1, redo); if (turn < 3) itemlist_clear(&b); }
    CHECK(redone == 1 && asks > 50 && asks <= 96 && b.n == 130 - asks, "many: %d asked, %d left, the rows again %d time(s)", asks, b.n, redone); itemlist_clear(&b); begun = ended = ""; } store_set("hideWatched", "false"); }
int main(void) {
  const char *dir = "/tmp/sb_hidewatched_test"; char cmd[200]; snprintf(cmd, sizeof cmd, "rm -rf %s && mkdir -p %s", dir, dir); if (system(cmd)) {} store_init(dir);
  t_hide(); printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
