/* tests/lists: the person's own lists and the one every profile shares (src/core/lists.c), and their rows on Home
   (src/core/homeslots.c), with the real store */
#include "core/homeslots.h"
#include "core/lists.h"
#include "core/store.h"
#include "cJSON.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
Uint32 SDL_GetTicks(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (Uint32)(t.tv_sec * 1000 + t.tv_nsec / 1000000); }
void plat_thread_background(int n) { (void)n; }
int live_type(const char *t) { return t && !strcmp(t, "tv"); }
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
static Item film(const char *id, const char *name) { Item it; memset(&it, 0, sizeof it); snprintf(it.id, sizeof it.id, "%s", id); snprintf(it.type, sizeof it.type, "movie"); snprintf(it.name, sizeof it.name, "%s", name); snprintf(it.poster, sizeof it.poster, "p/%s", id); it.cw = 1; it.progress = 0.5f; return it; }
void itemlist_clear(ItemList *l) { free(l->items); memset(l, 0, sizeof *l); }
static const char *order(const HomeSlot *s, int n) { static char b[600]; b[0] = 0; for (int i = 0; i < n; i++) { strcat(b, s[i].key); if (s[i].hidden) strcat(b, "*"); if (i < n - 1) strcat(b, ","); } return b; }
static void t_everyone(void) {
  Item a = film("tt1", "Uno"), b = film("tt2", "Due"); ItemList o; HomeSlot s[20]; char dir[600]; snprintf(dir, sizeof dir, "%s/p.json", store_data_dir());
  CHECK(!lists_count(LISTS_ALL) && !lists_has(LISTS_ALL, "tt1") && !lists_items(LISTS_ALL, &o), "empty"); int n0 = home_slots(s, 20, NULL, 0, 0);
  lists_toggle(LISTS_ALL, &a); lists_toggle(LISTS_ALL, &b); CHECK(lists_count(LISTS_ALL) == 2 && lists_has(LISTS_ALL, "tt1") && !lists_n(), "in it, no list of one's own made"); lists_new("Mia"); lists_toggle(0, &a);
  int n = home_slots(s, 20, NULL, 0, 0), k = -1; for (int i = 0; i < n; i++) if (!strcmp(s[i].key, "l:all")) k = i; CHECK(n == n0 + 2 && k >= 0 && s[k].d == LISTS_ALL && s[k].kind == 6 && !strcmp(s[k].title, LISTS_ALL_NAME) && !strcmp(s[k + 1].title, "Mia"), "its row on Home: %d of %d", k, n);
  store_person_attach(cJSON_CreateObject(), dir); CHECK(!lists_n() && lists_count(LISTS_ALL) == 2, "another profile: its own lists, the same shared one"); lists_toggle(LISTS_ALL, &a); CHECK(lists_items(LISTS_ALL, &o) == 1 && !strcmp(o.items[0].id, "tt2"), "taken out there"); itemlist_clear(&o);
  store_person_attach(NULL, NULL); CHECK(lists_count(LISTS_ALL) == 1 && lists_n() == 1 && lists_count(0) == 1, "and here, one's own untouched"); lists_delete(LISTS_ALL); CHECK(lists_count(LISTS_ALL) == 1 && lists_n() == 1, "never deleted"); CHECK(!strcmp(lists_id(LISTS_ALL), "all"), "its key"); lists_toggle(LISTS_ALL, &b); CHECK(!lists_count(LISTS_ALL), "emptied"); CHECK(home_slots(s, 20, NULL, 0, 0) == n0 + 1, "no row while it is empty"); }
static void t_lists(void) {
  Item a = film("tt1", "Uno"), c = film("tt2", "Due"); ItemList o; CHECK(!lists_n() && !lists_name(0)[0] && !lists_items(0, &o) && !lists_has(0, "tt1"), "none"); CHECK(lists_new("  ") == -1, "no name");
  CHECK(lists_new(" Natale ") == 0 && lists_new("Da vedere insieme") == 1 && lists_new("NATALE") == 0 && lists_n() == 2 && !strcmp(lists_name(0), "Natale"), "two, a name once"); lists_toggle(0, &a); lists_toggle(0, &c); lists_toggle(1, &a);
  CHECK(lists_count(0) == 2 && lists_has(0, "tt1") && !lists_has(1, "tt2"), "in"); CHECK(lists_items(0, &o) == 2 && !strcmp(o.items[0].id, "tt2") && !strcmp(o.items[1].name, "Uno") && !strcmp(o.items[1].poster, "p/tt1") && !o.items[0].cw && o.items[0].progress == 0, "the latest first, nothing of Continue Watching with them"); itemlist_clear(&o);
  lists_toggle(0, &c); CHECK(lists_count(0) == 1 && !lists_has(0, "tt2"), "out");
  static CatalogDef D[2]; snprintf(D[0].key, sizeof D[0].key, "hA"); snprintf(D[0].type, sizeof D[0].type, "movie"); snprintf(D[1].key, sizeof D[1].key, "hB"); snprintf(D[1].type, sizeof D[1].type, "series"); HomeSlot s[20]; char id0[16], id1[16], want[200]; snprintf(id0, 16, "%s", lists_id(0)); snprintf(id1, 16, "%s", lists_id(1));
  int n = home_slots(s, 20, D, 2, 0); snprintf(want, sizeof want, "cw,up,fy*,l:%s,l:%s,c:hA,c:hB", id0, id1); CHECK(!strcmp(order(s, n), want), "their rows before the catalogs: %s", order(s, n)); CHECK(s[3].kind == 6 && s[3].d == 0 && !strcmp(s[4].title, "Da vedere insieme"), "by their names");
  char lay[200]; snprintf(lay, sizeof lay, "{\"o\":[\"l:%s\",\"cw\",\"c:hA\"],\"h\":[\"l:%s\"]}", id1, id0); store_set("homeLayout", lay); n = home_slots(s, 20, D, 2, 0); CHECK(!strcmp(s[0].key + 2, id1) && s[0].d == 1, "moved: %s", order(s, n)); int h = 0; for (int i = 0; i < n; i++) if (!strcmp(s[i].key + 2, id0)) h = s[i].hidden; CHECK(h, "hidden");
  lists_delete(1); CHECK(lists_n() == 1 && !strcmp(lists_name(0), "Natale"), "deleted"); int k = lists_new("Altra"); CHECK(k == 1 && strcmp(lists_id(1), id1), "a new one never takes a deleted one's place"); n = home_slots(s, 20, D, 2, 0); CHECK(strcmp(s[0].key, "l:"), "%s", order(s, n)); store_set("homeLayout", "");
  for (int i = 0; i < 12; i++) { char b[20]; snprintf(b, sizeof b, "L%d", i); lists_new(b); } CHECK(lists_n() == LISTS_MAX && lists_new("one more") == -1, "eight lists"); for (int i = 0; i < LIST_ITEMS + 20; i++) { char b[20]; snprintf(b, sizeof b, "tx%d", i); Item x = film(b, b); lists_toggle(2, &x); } CHECK(lists_count(2) == LIST_ITEMS && lists_has(2, "tx119") && !lists_has(2, "tx0"), "a hundred titles in each");
  lists_new("Perch\xc3\xa9 no Perch\xc3\xa9 no Perch\xc3\xa9 no Perch\xc3\xa9 no Perch\xc3\xa9"); lists_delete(99); lists_toggle(99, &a); lists_delete(-1); CHECK(lists_n() == LISTS_MAX, "places that are not there"); }
int main(void) {
  const char *dir = "/tmp/sb_lists_test"; char cmd[200]; snprintf(cmd, sizeof cmd, "rm -rf %s && mkdir -p %s", dir, dir); if (system(cmd)) {} store_init(dir);
  t_everyone(); lists_delete(0); t_lists(); printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
