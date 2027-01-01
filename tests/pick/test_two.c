/* tests/pick: "Pick for me" for two (src/core/twoseen.c): what another profile of the account has seen, does not want, and likes, from its file and its picks */
#include "core/profiles.h"
#include "core/store.h"
#include "core/twoseen.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
Uint32 SDL_GetTicks(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (Uint32)(t.tv_sec * 1000 + t.tv_nsec / 1000000); }
void plat_thread_background(int n) { (void)n; }
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)

static const char *active = "main", *dir_; static Profile P2 = { .id = "p2", .name = "Sara" }; const char *profiles_active(void) { return active; } const Profile *profiles_get(const char *id) { return !strcmp(id, "p2") || !strcmp(id, "main") ? &P2 : NULL; } const char *profiles_file_of(const char *id, char *o, size_t c) { snprintf(o, c, "%s/other-%s.json", dir_, id); return o; }
int main(void) {
  static char d[] = "/tmp/sb_two_XXXXXX"; dir_ = mkdtemp(d); store_init(d);
  static const char F[] = "{\"lib\":{\"tt1\":{\"state\":{\"lastWatched\":\"2026-01-01T00:00:00Z\"}},\"tt2\":{\"state\":{\"timesWatched\":2}},\"tt3\":{\"state\":{\"lastWatched\":\"\"}},\"tt4\":{}},\"tasteMarks\":{\"tt5\":{\"m\":1},\"tt6\":{\"m\":3}}}"; char p[300]; profiles_file_of("p2", p, sizeof p); FILE *f = fopen(p, "w"); fputs(F, f); fclose(f); static const char PL[] = "{\"p\":[[\"tt7\",\"m\"],[\"tt8\",\"s\"]]}"; cache_write("taste:pool:v2:p2", (const unsigned char *)PL, strlen(PL)); store_writes_wait(); usleep(200000);
  CHECK(!two_on() && !two_out("tt1") && !two_likes("tt7"), "nobody"); two_open("p2"); CHECK(two_on() && two_out("tt1") && two_out("tt2") && !two_out("tt3") && !two_out("tt4") && !two_out("tt99") && two_out("tt5") && !two_out("tt6"), "what the other has seen or does not want"); CHECK(two_likes("tt7") && two_likes("tt8") && two_likes("tt6") && !two_likes("tt1"), "and likes");
  two_open(""); CHECK(!two_on() && !two_out("tt1"), "alone again"); two_open("main"); CHECK(!two_on(), "oneself"); two_open("nobody"); CHECK(!two_on(), "someone gone");
  printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
