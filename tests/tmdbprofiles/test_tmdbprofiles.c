/* The TMDB key for every profile, or only for the ones picked (src/core/tmdb.c). The store, the profiles, the frame clock and
   TMDB's answers are stand-ins. */
#include "cJSON.h"
#include "core/tmdb.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int bad, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { bad++; printf("FAILED line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* ---- stand-ins ---- */
static const char *dir; static unsigned frame = 1; static int (*savePhone)(const char *);
static char rAll[8], rNot[200], who[12] = "main"; static int people = 1;
const char *store_data_dir(void) { return dir; }
const char *store_get(const char *k, const char *def) { (void)k; return def; }
void store_set(const char *k, const char *v) { (void)k; (void)v; }
const char *store_root_get(const char *k, const char *def) { const char *v = !strcmp(k, "tmdbAll") ? rAll : !strcmp(k, "tmdbNot") ? rNot : ""; return *v ? v : def; }
void store_root_set(const char *k, const char *v) { if (!strcmp(k, "tmdbAll")) snprintf(rAll, sizeof rAll, "%s", v); else snprintf(rNot, sizeof rNot, "%s", v); }
const char *profiles_active(void) { return who; }
int profiles_on(void) { return people; }
const char *i18n_lang(void) { return "it"; }
double app_now(void) { return frame / 60.0; }
unsigned app_frame(void) { return frame; }
void plat_thread_background(int nice) { (void)nice; }
void httpd_set_key_handler(int (*fn)(const char *)) { savePhone = fn; }
unsigned net_get_hdr(const char *u, const char *h, NetCb cb, void *ud) { (void)u; (void)h; (void)cb; (void)ud; return 0; }
struct cJSON *net_json(const unsigned char *b) { return cJSON_Parse((const char *)b); }
void net_json_free(struct cJSON *j) { cJSON_Delete(j); }
unsigned char *net_fetch_sync_hdr(const char *u, const char *h, size_t *len, int *st, int ms) { (void)u; (void)h; (void)ms; *st = 200; *len = 2; return (unsigned char *)strdup("{}"); }

static void go(const char *id) { snprintf(who, sizeof who, "%s", id); frame++; }
int main(int argc, char **argv) {
  if (argc < 2) return 2;
  dir = argv[1]; { char p[600]; snprintf(p, sizeof p, "%s/tmdb.key", dir); FILE *f = fopen(p, "wb"); if (!f) return 2; fputs("0123456789abcdef0123456789abcdef", f); fclose(f); }
  CHECK(tmdb_has_key() && tmdb_has_own(), "the key kept on the TV"); CHECK(tmdb_all() && tmdb_for("main") && tmdb_for("aaaaaaa1"), "every profile has it to begin with");
  unsigned g = tmdb_generation(); go("aaaaaaa1"); CHECK(tmdb_has_key() && tmdb_generation() == g, "a switch between two that have it starts nothing again"); go("main");
  tmdb_set_for("aaaaaaa1", 0); CHECK(tmdb_for("aaaaaaa1"), "picked out, and still every profile"); tmdb_set_all(0); CHECK(!tmdb_for("aaaaaaa1") && tmdb_for("main") && tmdb_for("aaaaaaa2") && tmdb_for("aaaaaaa"), "the one without");
  CHECK(tmdb_has_key() && tmdb_generation() == g, "main keeps it, untouched"); go("aaaaaaa1"); CHECK(!tmdb_has_key() && tmdb_has_own(), "the other: no key, while one is here"); CHECK(tmdb_generation() != g, "the screens are told"); CHECK(!tmdb_wanted("tt1000001"), "nothing looked up");
  { char u[900], h[500]; CHECK(!tmdb_call("/movie/1", u, sizeof u, h, sizeof h) && !tmdb_call_any("/movie/1", u, sizeof u, h, sizeof h), "no call goes out with it"); }
  g = tmdb_generation(); CHECK(savePhone && savePhone("fedcba9876543210fedcba9876543210"), "another key, from the phone"); frame++; CHECK(!tmdb_has_key() && tmdb_has_own() && tmdb_generation() != g, "a new key changes nothing of who may use it, and is noticed");
  tmdb_set_for("aaaaaaa1", 1); CHECK(tmdb_has_key(), "given back at once, in the same frame"); CHECK(!rNot[0], "nobody left out: \"%s\"", rNot);
  tmdb_set_for("aaaaaaa1", 0); tmdb_set_for("aaaaaaa2", 0); tmdb_set_for("main", 0); tmdb_set_for("aaaaaaa2", 0); CHECK(!strcmp(rNot, "aaaaaaa1,main,aaaaaaa2"), "who goes without: \"%s\"", rNot);
  tmdb_set_for("main", 1); CHECK(!strcmp(rNot, "aaaaaaa1,aaaaaaa2"), "one taken from the middle: \"%s\"", rNot); people = 0; frame++; CHECK(tmdb_has_key(), "no profiles: the key is for whoever is here"); people = 1;
  go("aaaaaaa1"); tmdb_set_all(1); CHECK(tmdb_has_key(), "every profile again");
  tmdb_key_clear(); CHECK(!tmdb_has_key() && !tmdb_has_own(), "removed, for everyone");
  if (bad) printf("%d of %d checks FAILED\n", bad, checks); else printf("all ok (%d checks)\n", checks);
  return bad != 0;
}
