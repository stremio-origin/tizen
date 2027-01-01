#include "core/trlang.h"
#include <stdio.h>
#include <string.h>
static int bad, n;
#define CK(c) do { n++; if (!(c)) { bad++; printf("FAILED %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)
static char o[TRL_MAX][8];
#define H "https://vod.example/"
#define AUD(g, lang, extra) "#EXT-X-MEDIA:TYPE=AUDIO,LANGUAGE=\"" lang "\",GROUP-ID=\"" g "\",NAME=\"A, B\"," extra "URI=\"" H g "_" lang ".m3u8\"\n"
#define VAR(bw, peak, range, codecs, g, res, f) "#EXT-X-STREAM-INF:AVERAGE-BANDWIDTH=" bw ",BANDWIDTH=" peak ",VIDEO-RANGE=" range ",CODECS=\"" codecs "\",AUDIO=\"" g "\",RESOLUTION=" res "\r\n" H f "\r\n"
static const char M[] = "#EXTM3U\r\n#EXT-X-VERSION:7\r\n#EXT-X-CONTENT-STEERING:SERVER-URI=\"/s\"\r\n"
  AUD("he", "it-IT", "") AUD("hq", "it-IT", "CHARACTERISTICS=\"public.accessibility.describes-video\",") AUD("hq", "en-US", "") AUD("hq", "it-IT", "CHANNELS=\"2\",") AUD("ac3", "it-IT", "")
  "#EXT-X-I-FRAME-STREAM-INF:BANDWIDTH=9,CODECS=\"avc1.64\",RESOLUTION=1920x800,URI=\"" H "iframe.m3u8\"\r\n"
  VAR("600000", "800000", "SDR", "avc1.64001e,mp4a.40.5", "he", "640x266", "low.m3u8")
  VAR("4000000", "5400000", "SDR", "avc1.640028,mp4a.40.2", "hq", "1920x800", "mid.m3u8")
  VAR("4200000", "5600000", "SDR", "ac-3,avc1.640028", "ac3", "1920x800", "dolby.m3u8")
  VAR("6800000", "8900000", "SDR", "avc1.640028,mp4a.40.2", "hq", "1920x800", "high.m3u8")
  VAR("5000000", "6000000", "PQ", "avc1.640028,mp4a.40.2", "hq", "1920x800", "hdr.m3u8")
  VAR("5000000", "6000000", "SDR", "hvc1.2.4.L150,mp4a.40.2", "hq", "1920x800", "hevc.m3u8")
  VAR("9000000", "9900000", "SDR", "avc1.640033,mp4a.40.2", "hq", "3840x1600", "uhd.m3u8");
int main(void) {
  /* the choices */
  CK(trl_choices("it", "auto", "eng", "orig", o) == 3 && !strcmp(o[0], "it") && !strcmp(o[1], "en") && !strcmp(o[2], "orig"));
  CK(trl_choices("en", "auto", "eng", "orig", o) == 0);                                   /* an English app: as it always was */
  CK(trl_choices("en", "orig", "eng", "ita", o) == 0);
  CK(trl_choices("en", "ita", "none", "none", o) == 1 && !strcmp(o[0], "it"));
  CK(trl_choices("it", "auto", "ita", "eng", o) == 2 && !strcmp(o[1], "en"));             /* the same twice */
  CK(trl_choices("it", "ita", "orig", "eng", o) == 2 && !strcmp(o[1], "orig"));
  CK(trl_choices("pt-BR", "auto", "", "xx", o) == 1 && !strcmp(o[0], "pt-BR"));
  CK(trl_choices("it", NULL, NULL, NULL, o) == 0);
  CK(!strcmp(trl_lang("ita")->store, "it") && !strcmp(trl_lang("de")->store, "de") && !trl_lang("") && !trl_lang(NULL));
  /* a language's tag */
  CK(trl_match("it-IT", "it") == 2 && trl_match("it", "it") == 2 && !trl_match("en-US", "it") && !trl_match("", "it") && !trl_match("ita", "it"));
  CK(trl_match("es-MX", "es") == 1 && trl_match("es-ES", "es") == 2 && trl_match("es-MX", "es-419") == 2 && trl_match("pt-PT", "pt-BR") == 1 && trl_match("pt-BR", "pt-BR") == 2 && trl_match("nb-NO", "no") == 2);
  /* the page */
  char u[256];
#define PL "https://play-edge.itunes.apple.com/x/hls/playlist.m3u8?cc=IT"
  CK(trl_page_trailer("{\"videoUrl\":\"https://a/p.m3u8\",\"id\":\"uts.col.Trailers.umc.cmc.1\",\"items\":[{\"hlsUrl\":\"" PL "&a=1\"},{\"hlsUrl\":\"" PL "&a=2\"}],\"id\":\"uts.col.CastAndCrew.1\"}", u, sizeof u) && !strcmp(u, PL "&a=1"));
  CK(trl_page_trailer("\"hlsUrl\":\"" PL "&a=0\",\"id\":\"uts.col.Trailers.1\",\"hlsUrl\":\"https:\\/\\/play.itunes.apple.com\\/p.m3u8?a=1\\u0026b=2\"", u, sizeof u) && !strcmp(u, "https://play.itunes.apple.com/p.m3u8?a=1&b=2"));
  CK(!trl_page_trailer("\"id\":\"uts.col.Trailers.1\",\"items\":[],\"id\":\"uts.col.BonusContent.1\",\"hlsUrl\":\"" PL "\"", u, sizeof u) && !u[0]); /* an extra */
  CK(!trl_page_trailer("\"id\":\"uts.col.BonusContent.1\",\"hlsUrl\":\"" PL "\"", u, sizeof u));
  CK(!trl_page_trailer("\"id\":\"uts.col.Trailers.1\",\"hlsUrl\":\"https://evil.example/.itunes.apple.com/p.m3u8\"", u, sizeof u) && !u[0]);
  CK(!trl_page_trailer("\"id\":\"uts.col.Trailers.1\",\"hlsUrl\":\"" PL, u, sizeof u));   /* cut short */
  CK(!trl_page_trailer("\"id\":\"uts.col.Trailers.1\",\"hlsUrl\":\"" PL "\"", u, 40) && !u[0]);
  CK(!trl_page_trailer("", u, sizeof u) && !trl_page_trailer(NULL, u, sizeof u));
  /* the playlist */
  char p[8192];
  CK(trl_playlist(M, "it", 1920, 6e6, p, sizeof p) == 1);
  CK(strstr(p, H "mid.m3u8\n") && strstr(p, "URI=\"" H "hq_it-IT.m3u8\"") && strstr(p, "BANDWIDTH=5400000,") && strstr(p, "RESOLUTION=1920x800"));
  CK(!strstr(p, "en-US") && !strstr(p, "STEERING") && !strstr(p, "I-FRAME") && !strchr(p, '\r'));
  { int k = 0; for (const char *q = p; (q = strstr(q, "#EXT-X-STREAM-INF")); q++) k++; CK(k == 1); }
  CK(trl_playlist(M, "it", 1920, 9e6, p, sizeof p) == 1 && strstr(p, "high.m3u8"));
  CK(trl_playlist(M, "it", 1280, 3e6, p, sizeof p) == 1 && strstr(p, "low.m3u8") && strstr(p, "he_it-IT.m3u8"));
  CK(trl_playlist(M, "en", 1920, 6e6, p, sizeof p) == 1 && strstr(p, "hq_en-US.m3u8"));
  CK(trl_playlist(M, "de", 1920, 6e6, p, sizeof p) == 0 && !p[0]);                         /* that page's trailer isn't in it */
  CK(trl_playlist(M, "it", 1920, 6e6, p, 200) == 0 && !p[0]);
  { char k[sizeof M + 80]; snprintf(k, sizeof k, "%s#EXT-X-SESSION-KEY:METHOD=SAMPLE-AES,URI=\"skd://x\"\n", M); CK(trl_playlist(k, "it", 1920, 6e6, p, sizeof p) == -1); }
  CK(trl_playlist("<html>", "it", 1920, 6e6, p, sizeof p) == 0 && trl_playlist(NULL, "it", 1920, 6e6, p, sizeof p) == 0 && trl_playlist("#EXTM3U\n#EXT-X-STREAM-INF:BANDWIDTH", "it", 1920, 6e6, p, sizeof p) == 0);
  /* every cut of it: nothing read past its end */
  { static char c[sizeof M]; for (size_t i = 0; i < sizeof M; i++) { memcpy(c, M, i); c[i] = 0; trl_playlist(c, "it", 1920, 6e6, p, sizeof p); } n++; }
  /* the list of pages by name */
  { char k[82], f[8], c[3][64]; static const char *const N[][2] = { { "The Odyssey", "theodyssey" }, { "tt1375666", "tt1375666" }, { "Fast & Furious", "fastfurious" }, { "Law and Order", "laworder" }, { "Rosemary\xe2\x80\x99s Baby", "rosemarysbaby" }, { "Ocean's Eleven", "oceanseleven" },
      { "L'Odyss\xc3\xa9" "e", "lodyssee" }, { "WALL\xc2\xb7" "E", "walle" }, { "Fu\xc3\x9f" "ball \xc5\x81\xc3\xb3" "d\xc5\xba", "fussballlodz" }, { "Andor", "andor" }, { "Command and", "command" }, { "\xe5\x8d\x83", "" }, { "", "" }, { "Am\\u00e9lie", "amelie" }, { "Mission: Impossible - Fallout", "missionimpossiblefallout" } };
    for (size_t i = 0; i < sizeof N / sizeof *N; i++) { trl_key(N[i][0], k, sizeof k); if (strcmp(k, N[i][1])) printf("%s -> %s\n", N[i][0], k); CK(!strcmp(k, N[i][1])); }
    { char big[400]; memset(big, 'a', 399); big[399] = 0; trl_key(big, k, sizeof k); CK(strlen(k) == 80); trl_key("abc", k, 3); CK(!strcmp(k, "ab")); trl_key("\xe5", k, sizeof k); trl_key("x\\u00", k, sizeof k); trl_key(NULL, k, sizeof k); CK(!k[0]); }
    trl_list_file("theodyssey", f); printf("theodyssey in %s\n", f); CK(strlen(f) == 3); trl_list_file("", f); CK(!strcmp(f, "1c5"));
    static const char LS[] = "theodysse m aaa1 itfr\ntheodyssey m bbb2 frit\ntheodyssey m ccc3 defr\ntheodyssey s ddd4 it\ntheodyssey m eee5 deititus\ntheodyssey2 m fff6 it\ntheodyssey m ggg7";
    CK(trl_list_find(LS, "theodyssey", 0, "it", c, 3) == 2 && !strcmp(c[0], "umc.cmc.bbb2") && !strcmp(c[1], "umc.cmc.eee5")); CK(trl_list_find(LS, "theodyssey", 1, "it", c, 3) == 1 && !strcmp(c[0], "umc.cmc.ddd4"));
    CK(trl_list_find(LS, "theodyssey", 0, "ti", c, 3) == 0 && trl_list_find(LS, "theodyssey", 0, "it", c, 1) == 1 && !trl_list_find(LS, "", 0, "it", c, 3) && !trl_list_find(NULL, "x", 0, "it", c, 3) && !trl_list_find(LS, "x", 0, "", c, 3)); }
#define PG(y, d) "{\"@type\": \"Movie\", \"actor\": [{\"name\": \"Matt Damon\"}], \"datePublished\": \"" y "-07-17\", \"director\": [" d "], \"name\": \"Odissea\"}"
#define NOLAN "{\"@type\": \"Person\", \"name\": \"Christopher Nolan\"}"
  CK(trl_page_is(PG("2026", NOLAN), 2026, "Christopher Nolan") && trl_page_is(PG("2024", "{\"name\": \"X\"}, " NOLAN), 2026, "Y,Christopher Nolan"));
  CK(!trl_page_is(PG("2026", NOLAN), 2026, "Matt Damon") && !trl_page_is(PG("2016", NOLAN), 2026, "Christopher Nolan"));
  CK(trl_page_is(PG("2025", NOLAN), 2026, "") && !trl_page_is(PG("2024", NOLAN), 2026, "") && trl_page_is(PG("2026", ""), 2026, "Christopher Nolan"));
  CK(!trl_page_is("<html>", 2026, "") && !trl_page_is(NULL, 2026, "") && !trl_page_is(PG("2026", NOLAN), 0, "") && !trl_page_is("\"datePublished\"", 2026, ""));
  CK(trl_page_is("\"datePublished\":\"2026\",\"director\":[{\"name\":\"Al", 2026, "Al") && !trl_page_is("\"datePublished\":\"2026\",\"director\":[{\"name\":\"Al]", 2026, "Bo"));
  /* a clip's tag as one of ours; the languages worth looking for */
  CK(!strcmp(trl_tag("it-IT"), "it") && !strcmp(trl_tag("en-US"), "en") && !strcmp(trl_tag("pt-BR"), "pt-BR") && !strcmp(trl_tag("es-MX"), "es-419") && !strcmp(trl_tag("cmn"), "zh") && !trl_tag("xx")[0] && !trl_tag("")[0] && !trl_tag(NULL)[0]);
  { char w[TRL_MAX][8] = { "it", "en", "orig" }, a[TRL_ALT][8]; CK(trl_alts(w, 3, "ja", a) == 3 && !strcmp(a[0], "it") && !strcmp(a[1], "en") && !strcmp(a[2], "ja")); CK(trl_alts(w, 3, "", a) == 2 && trl_alts(w, 3, "it", a) == 2);
    char x[TRL_MAX][8] = { "fr", "de", "es" }; CK(trl_alts(x, 3, "ja", a) == 5 && !strcmp(a[3], "ja") && !strcmp(a[4], "en")); CK(trl_alts(w, 0, "ko", a) == 2 && !strcmp(a[0], "ko") && !strcmp(a[1], "en")); }
  { char o[8]; static const char LS[] = "tt12 m aaa1 it\ntt123 o ko\ntt12 o ja\r\ntt9 o xx\ntt7 o fr"; CK(trl_list_orig(LS, "tt12", o) && !strcmp(o, "ja")); CK(trl_list_orig(LS, "tt7", o) && !strcmp(o, "fr")); CK(!trl_list_orig(LS, "tt9", o) && !trl_list_orig(LS, "tt1", o) && !trl_list_orig(LS, "", o) && !trl_list_orig(NULL, "tt12", o) && !o[0]);
    char c[2][64]; CK(!trl_list_find("tt12 o ja\n", "tt12", 0, "ja", c, 2) && !trl_list_find("tt12 o ja\n", "tt12", 1, "ja", c, 2)); } /* (an app that doesn't know these lines passes over them) */
  printf("trailerlang: %d checks, %d failed\n", n, bad); return bad != 0;
}
