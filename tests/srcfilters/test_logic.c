/* tests/srcfilters: what clean sources leave out and what the filters show (src/core/srcfilter.c, src/core/srcsift.c),
   without a screen */
#include "core/best.h"
#include "core/i18n.h"
#include "core/json.h"
#include "core/srcsift.h"
#include "core/store.h"
#include <SDL2/SDL.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
Uint32 SDL_GetTicks(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (Uint32)(t.tv_sec * 1000 + t.tv_nsec / 1000000); }
void plat_thread_background(int n) { (void)n; }
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
const char *T(const char *en) { return en; } const char *T1(const char *en, const char *k, const char *v) { (void)k; (void)v; return en; }
static const char *lang = "it"; const char *i18n_lang(void) { return lang; }
const TvCaps *best_caps(void) { return NULL; } double best_net_mbps(void) { return 0; }
/* the details kept, by id */
static struct { char id[40]; cJSON *m; } MT[12]; static int nmt; cJSON *sb_meta_cached(const char *type, const char *id) { (void)type; for (int i = 0; i < nmt; i++) if (!strcmp(MT[i].id, id)) return MT[i].m; return NULL; }
static void meta(const char *id, const char *js) { cJSON *j = cJSON_Parse(js); CHECK(j, "test's own: %s", js); snprintf(MT[nmt].id, 40, "%s", id); MT[nmt++].m = j; }
static Stream mk(const char *title, double gb) { Stream s; memset(&s, 0, sizeof s); snprintf(s.url, sizeof s.url, "http://x/y"); snprintf(s.title, sizeof s.title, "%s", title); s.size = gb * 1073741824.0; return s; }
static void t_sift(void) {
  static Stream s[12]; unsigned char w[12]; meta("tt100", "{\"name\":\"Heat\",\"year\":\"1995\",\"releaseInfo\":\"1995\"}"); int n = 0;
  s[n++] = mk("Heat.1995.2160p.BluRay.REMUX.HEVC.ITA.ENG", 60); s[n++] = mk("Heat.1995.1080p.BluRay.x264", 12); s[n++] = mk("Heat.1995.1080p.WEB-DL.ITA", 4); s[n++] = mk("Heat.1995.HDCAM.1080p", 2);
  s[n++] = mk("Casino.2001.1080p.BluRay.x264", 12); s[n++] = mk("La sfida 1995 1080p BluRay ITA", 9); s[n++] = mk("Heat.1995.1080p.BluRay.exe", 0.01); snprintf(s[n - 1].filename, sizeof s[0].filename, "Heat.1995.1080p.BluRay.exe");
  sift_judge(s, n, "movie", "tt100", w); CHECK(!w[0] && !w[1] && !w[2], "the film: %d %d %d", w[0], w[1], w[2]); CHECK(w[3] == SIFT_CAM, "from a cinema: %d", w[3]); CHECK(w[4] == SIFT_TITLE, "another film, its year too: %d", w[4]); CHECK(!w[5], "its Italian name: %d", w[5]); CHECK(w[6] == SIFT_JUNK, "a program: %d", w[6]);
  Sift f = sift_get(); CHECK(f.clean && !f.lang && !f.res && !f.gb, "as it comes"); CHECK(!strcmp(sift_lang(), "ita"), "%s", sift_lang()); store_set("defaultAudioTrack", "jpn"); CHECK(!strcmp(sift_lang(), "jpn"), "the audio chosen"); store_set("defaultAudioTrack", "orig"); CHECK(!strcmp(sift_lang(), "ita"), "the app's"); lang = "pt-BR"; CHECK(!strcmp(sift_lang(), "por"), "%s", sift_lang()); lang = "it";
  CHECK(sift_shows(&f, &s[1], 0) && !sift_shows(&f, &s[3], SIFT_CAM), "clean"); sift_turn(&f, 0); CHECK(sift_shows(&f, &s[0], 0) && !sift_shows(&f, &s[1], 0) && sift_shows(&f, &s[2], 0), "Italian"); sift_turn(&f, 1); CHECK(f.res == 2160 && sift_shows(&f, &s[0], 0) && !sift_shows(&f, &s[2], 0), "4K"); sift_turn(&f, 1); CHECK(f.res == 1080 && sift_shows(&f, &s[2], 0) && !sift_shows(&f, &s[0], 0), "1080p");
  sift_turn(&f, 1); CHECK(!f.res, "round"); sift_turn(&f, 2); CHECK(f.gb == 40 && !sift_shows(&f, &s[0], 0) && sift_shows(&f, &s[2], 0), "40 GB"); for (int i = 0; i < 3; i++) sift_turn(&f, 2); CHECK(f.gb == 5, "5 GB"); Stream q = mk("Heat 1995 1080p ITA", 0); CHECK(sift_shows(&f, &q, 0), "a size nobody says"); sift_set(&f); Sift g = sift_get(); CHECK(g.gb == 5 && g.lang && g.clean, "kept"); q.url[0] = 0; CHECK(sift_shows(&f, &q, 0), "a web page");
  sift_turn(&f, 3); CHECK(!f.clean && sift_shows(&f, &s[2], SIFT_TITLE), "clean off");
  StreamGroup G; memset(&G, 0, sizeof G); G.n = n; G.items = malloc(sizeof *s * (size_t)n); memcpy(G.items, s, sizeof *s * (size_t)n); CHECK(sift_clean(&G, "movie", "tt100") == 3 && G.n == 4 && !strcmp(G.items[3].title, s[5].title), "for the choices made alone: %d", G.n); store_set("srcClean", "false"); CHECK(!sift_clean(&G, "movie", "tt100"), "off"); store_set("srcClean", "true"); free(G.items);
  Stream c[2] = { mk("Heat.1995.HDCAM", 2), mk("Heat 1995 TELESYNC", 2) }; sift_judge(c, 2, "movie", "tt100", w); CHECK(!w[0] && !w[1], "nothing else: kept");
  meta("tt200", "{\"name\":\"Una serie\",\"releaseInfo\":\"2019-\",\"videos\":[{\"id\":\"tt200:1:1\",\"season\":1,\"episode\":1},{\"id\":\"tt200:1:2\",\"season\":1,\"episode\":2},{\"id\":\"tt200:2:1\",\"season\":2,\"episode\":1},{\"id\":\"tt200:2:2\",\"season\":2,\"episode\":2}]}");
  Stream e[4] = { mk("Una.serie.S02E02.1080p.WEB", 2), mk("Una.serie.S02E01.1080p.WEB", 2), mk("Una serie S01E02 1080p", 2), mk("Una serie 1080p", 2) }; sift_judge(e, 4, "series", "tt200:2:2", w); CHECK(!w[0] && w[1] == SIFT_EPISODE && w[2] == SIFT_EPISODE && !w[3], "the episode: %d %d %d %d", w[0], w[1], w[2], w[3]); sift_judge(s, 4, "tv", "ch", w); CHECK(!w[3], "a channel: untouched"); sift_judge(NULL, 0, "movie", "tt100", w);
  /* an anime's releases say the number alone; a film in parts; English hardly ever said */
  meta("tt501", "{\"name\":\"Kagurabachi\",\"releaseInfo\":\"2027-\"}"); Stream k[4] = { mk("[Group] Kagurabachi - 05 [1080p]", 1), mk("[Group] Kagurabachi - 05v2 (1080p)", 1), mk("[Group] Kagurabachi - 06 [1080p]", 1), mk("Kagurabachi.S01E05.1080p.WEB", 1) };
  sift_judge(k, 4, "series", "tt501:1:5", w); CHECK(!w[0] && !w[1] && w[2] && !w[3], "by its number alone: %d %d %d %d", w[0], w[1], w[2], w[3]);
  meta("tt502", "{\"name\":\"Wicked\",\"year\":\"2024\",\"releaseInfo\":\"2024\"}"); Stream p[2] = { mk("Wicked.Part.I.2024.1080p.WEB", 5), mk("Wicked.Game.2024.1080p.WEB", 5) }; sift_judge(p, 2, "movie", "tt502", w); CHECK(!w[0] && w[1] == SIFT_TITLE, "its first part: %d %d", w[0], w[1]);
  Sift en; memset(&en, 0, sizeof en); en.lang = 1; store_set("defaultAudioTrack", "eng"); Stream q1 = mk("Heat.1995.1080p.BluRay.x264", 9), q2 = mk("Heat.1995.1080p.ITA", 9); CHECK(sift_shows(&en, &q1, 0) && !sift_shows(&en, &q2, 0), "English, seldom said"); store_set("defaultAudioTrack", "orig"); }
int main(void) { static char d[] = "/tmp/sb_srcfilters_XXXXXX"; if (!mkdtemp(d)) return 1; store_init(d); t_sift(); for (int i = 0; i < nmt; i++) cJSON_Delete(MT[i].m); printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
