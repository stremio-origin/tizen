/* tests/recentq: the last searches (src/core/recentq.c), with the real store: a half-typed word made whole from the title
   that was opened, each once, the latest first, eight at most, and each profile its own */
#include "core/recentq.h"
#include "core/store.h"
#include "cJSON.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
Uint32 SDL_GetTicks(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (Uint32)(t.tv_sec * 1000 + t.tv_nsec / 1000000); }
void plat_thread_background(int n) { (void)n; }
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
static void t_recent(void) {
  char l[RECENTQ_MAX][128], b[128]; CHECK(!recentq_list(l, RECENTQ_MAX), "none yet"); static const char *const W[][3] = { { "harry pot", "Harry Potter and the Goblet of Fire", "Harry Potter" }, { "dun", "Dune: Part Two", "Dune" }, { " dune ", "Dune", "Dune" }, { "office", "The Office", "Office" }, { "une", "Dune", "une" }, { "perche", "Perch\xc3\xa9 s\xc3\xac", "Perch\xc3\xa9" }, { "abc", "", "abc" }, { "", "Dune", "" } };
  for (size_t i = 0; i < sizeof W / sizeof *W; i++) { recentq_words(W[i][0], W[i][1], b, sizeof b); if (i != 5) CHECK(!strcmp(b, W[i][2]), "\"%s\" kept as \"%s\"", W[i][0], b); }
  recentq_add("dun", "Dune"); recentq_add("harry pot", "Harry Potter"); recentq_add("DUNE", "Dune"); recentq_add("x", ""); CHECK(recentq_list(l, RECENTQ_MAX) == 2 && !strcmp(l[0], "Dune") && !strcmp(l[1], "Harry Potter"), "each once, the latest first");
  for (int i = 0; i < 20; i++) { snprintf(b, sizeof b, "title %d", i); recentq_add(b, ""); } CHECK(recentq_list(l, RECENTQ_MAX) == RECENTQ_MAX && !strcmp(l[0], "title 19") && !strcmp(l[7], "title 12"), "eight at most"); CHECK(recentq_list(l, 3) == 3, "as many as asked"); recentq_clear(); CHECK(!recentq_list(l, RECENTQ_MAX), "cleared"); }
static void t_person(void) {
  char l[RECENTQ_MAX][128], dir[600]; snprintf(dir, sizeof dir, "%s/p.json", store_data_dir()); recentq_add("dune", "Dune"); store_person_attach(cJSON_CreateObject(), dir); CHECK(!recentq_list(l, RECENTQ_MAX), "another profile: none of the first one's");
  recentq_add("alien", "Alien"); store_person_attach(NULL, NULL); CHECK(recentq_list(l, RECENTQ_MAX) == 1 && !strcmp(l[0], "Dune"), "and back: its own"); }
int main(void) {
  const char *dir = "/tmp/sb_recentq_test"; char cmd[200]; snprintf(cmd, sizeof cmd, "rm -rf %s && mkdir -p %s", dir, dir); if (system(cmd)) {} store_init(dir);
  t_recent(); t_person(); printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
