/* tests/stinger: a film's scene during or after its credits: when TMDB is asked, what its keywords say, what is kept */
#include "core/i18n.h"
#include "core/json.h"
#include "core/net.h"
#include "core/stinger.h"
#include "core/store.h"
#include "core/tmdb.h"
#include <SDL2/SDL.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
Uint32 SDL_GetTicks(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (Uint32)(t.tv_sec * 1000 + t.tv_nsec / 1000000); }
void plat_thread_background(int n) { (void)n; }
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
const char *T(const char *en) { return en; }
/* TMDB */
static int key_ = 1, nreq; static NetCb rcb; static void *rud; static char rpath[200]; int tmdb_has_key(void) { return key_; } unsigned tmdb_request(const char *p, NetCb cb, void *ud) { nreq++; rcb = cb; rud = ud; snprintf(rpath, sizeof rpath, "%s", p); return 1; }
cJSON *net_json(const unsigned char *b) { return b ? cJSON_Parse((const char *)b) : NULL; } void net_json_free(cJSON *j) { cJSON_Delete(j); }
static void ans(const char *js) { NetCb c = rcb; void *u = rud; rcb = NULL; c(js ? 200 : 0, (const unsigned char *)js, js ? strlen(js) : 0, u); }
static void t_sting(void) {
  key_ = 0; CHECK(!stinger_of("movie", "tt1") && !nreq, "no key: nothing said"); key_ = 1; CHECK(!stinger_of("series", "tt1") && !stinger_of("movie", "kitsu:1") && !nreq, "films only"); CHECK(stinger_of("movie", "tt1") == -1 && nreq == 1 && strstr(rpath, "/find/tt1?"), "%s", rpath); CHECK(stinger_of("movie", "tt1") == -1 && nreq == 1, "asked once");
  ans("{\"movie_results\":[{\"id\":24428}]}"); CHECK(nreq == 2 && !strcmp(rpath, "/movie/24428/keywords"), "%s", rpath); ans("{\"id\":24428,\"keywords\":[{\"id\":9715,\"name\":\"superhero\"},{\"id\":179430,\"name\":\"aftercreditsstinger\"}]}"); CHECK(stinger_of("movie", "tt1") == STING_AFTER && nreq == 2, "after"); CHECK(!strcmp(stinger_words(STING_AFTER), "A scene after the credits") && !*stinger_words(0) && !*stinger_words(-1), "its words");
  stinger_of("movie", "tt2"); ans("{\"movie_results\":[{\"id\":2}]}"); ans("{\"keywords\":[{\"name\":\"duringcreditsstinger\"},{\"name\":\"aftercreditsstinger\"}]}"); CHECK(stinger_of("movie", "tt2") == 3, "both"); stinger_of("movie", "tt3"); ans("{\"movie_results\":[]}"); CHECK(!stinger_of("movie", "tt3"), "not a film there"); stinger_of("movie", "tt4"); ans("{\"movie_results\":[{\"id\":4}]}"); ans("{\"keywords\":[]}"); CHECK(!stinger_of("movie", "tt4"), "not marked");
  int n = nreq; stinger_of("movie", "tt5"); ans(NULL); CHECK(stinger_of("movie", "tt5") == -1 && nreq == n + 1, "no network: not asked every moment"); for (int i = 0; i < 16; i++) { char id[12]; snprintf(id, sizeof id, "tt7%d", i); stinger_of("movie", id); ans("{\"movie_results\":[]}"); } usleep(1000000); /* (written by a thread of its own) */ n = nreq; CHECK(stinger_of("movie", "tt1") == STING_AFTER && nreq == n, "kept on the disk"); }
int main(void) { static char d[] = "/tmp/sb_stinger_XXXXXX"; if (!mkdtemp(d)) return 1; store_init(d); t_sting(); printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
