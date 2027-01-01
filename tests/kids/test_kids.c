/* tests/kids: a Kids profile's choices (src/core/kids.c): genres read in the addons' languages, TMDB's ids, the list
   kept in order, the ages. The profiles are stubbed: only whether the one in use is a Kids profile */
#include "core/kids.h"
#include "core/profiles.h"
#include <stdio.h>
#include <string.h>

static int kidsNow, fails, checks;
int profiles_on(void) { return 1; }
const char *profiles_active(void) { return "k1"; }
int profiles_kids(const char *id) { return kidsNow && !strcmp(id, "k1"); }
#define CHECK(c) do { checks++; if (!(c)) { fails++; fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

static int cls(const char *json) { cJSON *m = cJSON_Parse(json); int k = kids_class_meta(m); cJSON_Delete(m); return k; }

int main(void) {
  /* genres */
  CHECK(cls("{\"genres\":[\"Animation\",\"Adventure\",\"Comedy\"]}") == KG_KIDS);
  CHECK(cls("{\"genres\":[\"Animazione\",\"Famiglia\"]}") == KG_KIDS);
  CHECK(cls("{\"genres\":[\" family \"]}") == KG_KIDS);
  CHECK(cls("{\"genres\":[\"Animation\",\"Horror\"]}") == KG_NOT);          /* any one that says no wins */
  CHECK(cls("{\"genres\":[\"Famiglia\",\"Thriller\"]}") == KG_NOT);
  CHECK(cls("{\"genres\":[\"Drama\",\"Romance\"]}") == KG_NOT);             /* genres known, none for children */
  CHECK(cls("{\"genres\":[\"Warrior\",\"Family\"]}") == KG_KIDS);           /* whole names only */
  CHECK(cls("{\"genres\":[]}") == KG_UNKNOWN);
  CHECK(cls("{\"name\":\"x\"}") == KG_UNKNOWN);
  CHECK(cls("{\"genre\":[\"Kids\"]}") == KG_KIDS);
  CHECK(cls("{\"links\":[{\"category\":\"Genres\",\"name\":\"Animation\"},{\"category\":\"Cast\",\"name\":\"Horror\"}]}") == KG_KIDS); /* only the Genres links */
  CHECK(cls("{\"kg\":2,\"genres\":[\"Animation\"]}") == KG_NOT);            /* a kept slim copy: decided already */
  CHECK(kids_class_meta(NULL) == KG_UNKNOWN);
  /* TMDB */
  unsigned short a[] = { 16, 35 }, b[] = { 10751, 27 }, c[] = { 18 };
  CHECK(kids_class_tmdb(a, 2) == KG_KIDS); CHECK(kids_class_tmdb(b, 2) == KG_NOT); CHECK(kids_class_tmdb(c, 1) == KG_NOT); CHECK(kids_class_tmdb(a, 0) == KG_UNKNOWN);
  /* the list: untouched off a Kids profile, only KG_KIDS kept (in order) on one */
  Item it[5]; memset(it, 0, sizeof it); int kg[5] = { KG_KIDS, KG_NOT, KG_UNKNOWN, KG_KIDS, KG_NOT };
  for (int i = 0; i < 5; i++) { snprintf(it[i].id, sizeof it[i].id, "tt%d", i); it[i].kg = kg[i]; }
  ItemList l = { it, 5, 5 };
  kidsNow = 0; CHECK(!kids_on()); CHECK(kids_filter_list(&l) == 0 && l.n == 5);
  kidsNow = 1; CHECK(kids_on()); CHECK(kids_filter_list(&l) == 3 && l.n == 2); CHECK(!strcmp(l.items[0].id, "tt0") && !strcmp(l.items[1].id, "tt3"));
  CHECK(kids_filter_list(NULL) == 0);
  /* ages */
  ParGuide g; memset(&g, 0, sizeof g); CHECK(kids_age_of_guide(&g) == -1); CHECK(kids_age_of_guide(NULL) == -1);
  g.n = 2; g.lvl[0] = PG_MILD; g.lvl[1] = PG_MILD; CHECK(kids_age_of_guide(&g) == 7);
  g.lvl[1] = PG_MODERATE; CHECK(kids_age_of_guide(&g) == 13);
  g.lvl[0] = PG_SEVERE; CHECK(kids_age_of_guide(&g) == 16);
  CHECK(kids_age_ok(-1)); CHECK(kids_age_ok(0)); CHECK(kids_age_ok(12)); CHECK(!kids_age_ok(13)); CHECK(!kids_age_ok(18));
  /* the two sources as one age: the official rating first, the guide where there is none or for what is severe */
  CHECK(kids_age_of(6, 13) == 6); CHECK(kids_age_of(0, -1) == 0); CHECK(kids_age_of(-1, 13) == 13); CHECK(kids_age_of(-1, -1) == -1); CHECK(kids_age_of(6, 16) == 16); CHECK(kids_age_of(14, 7) == 14);
  if (fails) { fprintf(stderr, "%d of %d checks failed\n", fails, checks); return 1; }
  printf("all ok (%d checks)\n", checks); return 0;
}
