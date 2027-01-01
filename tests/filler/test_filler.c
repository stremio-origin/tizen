/* tests/filler: which episodes of an anime are filler, by its own numbers and by its place under an IMDb title, and the
   next one that is part of the story (src/core/filler.c). Given the list as published, a known series' numbers in it */
#include "core/filler.h"
#include "core/json.h"
#include "core/net.h"
#include "core/store.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
Uint32 SDL_GetTicks(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (Uint32)(t.tv_sec * 1000 + t.tv_nsec / 1000000); }
void plat_thread_background(int n) { (void)n; }
static int asked; static NetCb netCb; static void *netUd;
unsigned net_get(const char *u, NetCb cb, void *ud) { (void)u; asked++; netCb = cb; netUd = ud; return 1; }
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
static cJSON *eps(const char *id, int s1, int s2, int s3, int s4) { int n[5] = { 2, s1, s2, s3, s4 }; cJSON *a = cJSON_CreateArray(); for (int s = 4; s >= 0; s--) for (int e = 1; e <= n[s]; e++) { cJSON *v = cJSON_CreateObject(); char b[40]; snprintf(b, sizeof b, "%s:%d:%d", id, s, e); cJSON_AddStringToObject(v, "id", b); cJSON_AddNumberToObject(v, "season", s); cJSON_AddNumberToObject(v, "episode", e); cJSON_AddItemToArray(a, v); } return a; }
static const char *nx(const char *vid, cJSON *v, int *sk) { const cJSON *e = filler_next(vid, v, sk); return e ? js_str(e, "id", "") : "-"; }
static void t_filler(void) {
  static const char L[] = "{\"v\":1,\"a\":[{\"m\":1,\"k\":10,\"l\":100,\"i\":\"tt1\",\"s\":1,\"o\":0,\"n\":50,\"f\":\"24\"},{\"m\":2,\"k\":20,\"i\":\"tt2\",\"s\":0,\"o\":0,\"n\":220,\"f\":\"26,97,101-106\"},{\"k\":30,\"i\":\"tt3\",\"s\":1,\"o\":0,\"n\":12,\"f\":\"3\"},{\"k\":31,\"i\":\"tt3\",\"s\":2,\"o\":0,\"n\":12,\"f\":\"5-6,12\"},{\"k\":32,\"i\":\"tt3\",\"s\":2,\"o\":12,\"n\":10,\"f\":\"1\"}]}"; int sk;
  CHECK(!filler_is("tt1:1:24", NULL), "no list yet"); unsigned v0 = filler_version(); filler_ask(); CHECK(asked == 1 && netCb, "asked once"); filler_ask(); CHECK(asked == 1, "not twice"); netCb(200, (const unsigned char *)L, strlen(L), netUd); CHECK(filler_version() != v0, "here"); CHECK(!filler_take("{}") && !filler_take("no") && !filler_take("{\"v\":2,\"a\":[{}]}") && !filler_take(NULL), "not a list: the one there stays");
  CHECK(filler_is("kitsu:10:24", NULL) && filler_is("mal:1:24", NULL) && filler_is("anilist:100:24", NULL) && !filler_is("kitsu:10:23", NULL) && !filler_is("kitsu:24", NULL) && !filler_is("kitsu:10:51", NULL) && !filler_is("yt:10:24", NULL), "by its own number");
  cJSON *a = eps("tt1", 50, 0, 0, 0), *b = eps("tt1", 25, 25, 0, 0), *c = eps("tt2", 55, 55, 55, 55), *d = eps("tt2", 55, 55, 55, 30), *e = eps("tt3", 12, 22, 0, 0);
  CHECK(filler_is("tt1:1:24", a) && !filler_is("tt1:1:25", a) && !filler_is("tt1:0:1", a) && !filler_is("tt1", a), "its season"); CHECK(filler_is("tt1:1:24", b) && !filler_is("tt1:2:24", b), "one season there, two here");
  CHECK(filler_is("tt2:1:26", c) && filler_is("tt2:2:42", c) && filler_is("tt2:2:46", c) && filler_is("tt2:2:51", c) && !filler_is("tt2:2:52", c) && !filler_is("tt2:2:26", c), "counted from the first"); CHECK(!filler_is("tt2:1:26", d), "numbers that do not add up: nothing");
  CHECK(filler_is("tt3:1:3", e) && !filler_is("tt3:1:5", e) && filler_is("tt3:2:5", e) && !filler_is("tt3:2:3", e) && filler_is("tt3:2:13", e) && filler_is("tt3:2:12", e), "a season each, and two parts of one"); CHECK(!filler_is("tt33:1:3", e), "another title");
  CHECK(!strcmp(nx("tt2:2:45", c, &sk), "tt2:2:52") && sk == 6, "past six: %s, %d", nx("tt2:2:45", c, &sk), sk); CHECK(!strcmp(nx("tt3:2:11", e, &sk), "tt3:2:14") && sk == 2, "two parts"); CHECK(!strcmp(nx("tt1:1:25", b, &sk), "tt1:2:1") && !sk, "the next season"); CHECK(!strcmp(nx("tt1:1:50", a, &sk), "-") && !strcmp(nx("tt1:0:1", a, &sk), "-") && !strcmp(nx("x", a, &sk), "-"), "nothing after");
  cJSON_Delete(a); cJSON_Delete(b); cJSON_Delete(c); cJSON_Delete(d); cJSON_Delete(e); CHECK(!filler_skip_on(), "off until asked for"); }
int main(int argc, char **argv) {
  const char *dir = "/tmp/sb_filler_test"; char cmd[200]; snprintf(cmd, sizeof cmd, "rm -rf %s && mkdir -p %s", dir, dir); if (system(cmd)) {} store_init(dir);
  if (argc > 1) { FILE *f = fopen(argv[1], "rb"); static char b[1 << 20]; size_t n = fread(b, 1, sizeof b - 1, f); b[n] = 0; fclose(f); CHECK(filler_take(b), "the list as published"); CHECK(filler_is("mal:20:26", NULL) && filler_is("mal:20:101", NULL) && !filler_is("mal:20:1", NULL) && !filler_is("mal:20:133", NULL), "Naruto's numbers"); printf("the published list: %d checks, %d failed\n", checks, fails); return fails != 0; }
  t_filler(); printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
