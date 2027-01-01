#include <time.h>
static double clockNow = 1000;
static int fake_clock(int id, struct timespec *t) { (void)id; t->tv_sec = (time_t)clockNow; t->tv_nsec = (long)((clockNow - (double)(time_t)clockNow) * 1e9); return 0; }
#define clock_gettime fake_clock
#include "core/trailer.c"
#undef clock_gettime

static int bad, n;
#define CK(c) do { n++; if (!(c)) { bad++; printf("FAILED %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)

/* the app around it */
static const char *ui = "it", *l1 = "auto", *l2 = "eng", *l3 = "orig";
const char *i18n_lang(void) { return ui; }
const char *store_get(const char *k, const char *d) { return !strcmp(k, "trailerLang1") ? l1 : !strcmp(k, "trailerLang2") ? l2 : !strcmp(k, "trailerLang3") ? l3 : d; }
double best_net_mbps(void) { return 50; }
int subs_parse_any(const char *t, Cue **c) { (void)t; *c = NULL; return 0; }
static char served[8192];
int hproxy_text(const char *name, const char *text, char *out, size_t cap) { snprintf(served, sizeof served, "%s", text); snprintf(out, cap, "http://127.0.0.1:1/t/1/%s", name); return 1; }
struct cJSON *net_json(const unsigned char *b) { return b ? cJSON_Parse((const char *)b) : NULL; }
void net_json_free(struct cJSON *j) { cJSON_Delete(j); }

/* the network: asked, then answered when the test says so */
typedef struct { char url[2048]; NetCb cb; void *ud; } Rq;
static Rq q[64]; static int nq, asked;
static unsigned ask(const char *u, NetCb cb, void *ud) { snprintf(q[nq].url, sizeof q[nq].url, "%s", u); q[nq].cb = cb; q[nq++].ud = ud; asked++; return 1; }
unsigned net_get_timeout(const char *u, int ms, NetCb cb, void *ud) { (void)ms; return ask(u, cb, ud); }
unsigned net_get_hdr(const char *u, const char *h, NetCb cb, void *ud) { (void)h; return ask(u, cb, ud); }
unsigned net_post_hdr_t(const char *u, const char *b, const char *ct, const char *h, int ms, NetCb cb, void *ud) { (void)b; (void)ct; (void)h; (void)ms; return ask(u, cb, ud); }

#define VID(name, lang, f) "{\"node\":{\"name\":{\"value\":\"" name "\",\"language\":\"" lang "\"},\"runtime\":{\"value\":120},\"contentType\":{\"id\":\"amzn1.imdb.video.contenttype.trailer\"},\"timedTextTracks\":[],\"playbackURLs\":[" \
  "{\"url\":\"https://imdb/" f "1080.mp4\",\"mimeType\":\"video/mp4\",\"videoDefinition\":\"DEF_1080p\"},{\"url\":\"https://imdb/" f "480.mp4\",\"mimeType\":\"video/mp4\",\"videoDefinition\":\"DEF_480p\"},{\"url\":\"https://imdb/" f ".m3u8\",\"mimeType\":\"application/x-mpegurl\",\"videoDefinition\":\"DEF_AUTO\"}]}}"
#define IMDB(v) "{\"data\":{\"title\":{\"primaryVideos\":{\"edges\":[" v "]}}}}"
static const char *imdb, *ids, *page, *master, *meta, *list, *page2; /* what each answers (NULL: a failure) */
static int amAsks, nList;
static const char *answer(const char *u) {
  if (strstr(u, "graphql.imdb")) return imdb;
  CK(!strstr(u, "wikidata"));
  if (strstr(u, "trailer-pages/v1/")) { char f[8]; trl_list_file("tt0000042", f); if (strstr(u, f)) { amAsks++; return ids; } nList++; trl_list_file("odyssey", f); CK(strstr(u, f) != NULL); return list; }
  if (strstr(u, "umc.cmc.no1")) { amAsks++; return page2; }
  if (strstr(u, "tv.apple.com")) { amAsks++; CK(strstr(u, "/it/movie/umc.cmc.ab1") || strstr(u, "/it/show/umc.cmc.ab2") || strstr(u, "/fr/movie/umc.cmc.ab1") || strstr(u, "/jp/movie/umc.cmc.ab1")); return page; }
  if (strstr(u, "itunes.apple.com")) { amAsks++; return master; }
  if (strstr(u, "imdb/")) return "#EXTM3U\n#EXT-X-STREAM-INF:BANDWIDTH=1,RESOLUTION=1920x800\nbest/v.m3u8\n";
  if (strstr(u, "cinemeta")) return strstr(u, "/movie/") ? meta : "{\"meta\":{}}";
  return NULL; }
/* every request whose address has this in it, answered now; those they lead to wait */
static int let(const char *part) { int k = 0, m = nq; Rq w[64]; memcpy(w, q, sizeof w); nq = 0; for (int i = 0; i < m; i++) if (!strstr(w[i].url, part)) q[nq++] = w[i];
  for (int i = 0; i < m; i++) if (strstr(w[i].url, part)) { const char *a = answer(w[i].url); w[i].cb(a ? 200 : 0, (const unsigned char *)(a ? a : ""), a ? strlen(a) : 0, w[i].ud); k++; }
  return k; }
static Trailer got; static int nGot; static char gotErr[32];
static void cb(const Trailer *t, const char *err, void *ud) { (void)ud; nGot++; memset(&got, 0, sizeof got); gotErr[0] = 0; if (t) got = *t; else snprintf(gotErr, sizeof gotErr, "%s", err ? err : "?"); }
static void orig_cb(const char *t, void *ud) { snprintf(ud, 9, "+%s", t); }
static void drain(void) { for (int i = 0; i < 40 && (nq || jobs); i++) { let(""); clockNow += 0.3; trailer_tick(); } }
static void fresh(void) { Memo *all[] = { imdbCache, imdbFail, ytCache, ytFail, ytCap, cineYt, trCache, amIds, amUrls, amMeta }; for (size_t a = 0; a < sizeof all / sizeof *all; a++) for (int i = 0; i < MEMO_N; i++) { cJSON_Delete(all[a][i].v); all[a][i].v = NULL; }
  nq = asked = amAsks = nGot = nList = 0; meta = "{\"meta\":{}}"; list = NULL; page2 = NULL; memset(&got, 0, sizeof got); ui = "it"; l1 = "auto"; l2 = "eng"; l3 = "orig"; imdb = IMDB(VID("Official Trailer", "en", "en")); ids = "tt000004 m no1 it\ntt0000042 m ab1 frit\n";
  page = "{\"id\":\"uts.col.Trailers.umc.cmc.ab1\",\"items\":[{\"hlsUrl\":\"https://play.itunes.apple.com/p.m3u8?cc=IT\"}]}";
  master = "#EXTM3U\n#EXT-X-MEDIA:TYPE=AUDIO,LANGUAGE=\"it-IT\",GROUP-ID=\"a\",URI=\"https://v/it.m3u8\"\n#EXT-X-STREAM-INF:BANDWIDTH=5000000,CODECS=\"avc1.640028,mp4a.40.2\",AUDIO=\"a\",RESOLUTION=1920x800\nhttps://v/p.m3u8\n"; }
#define IS(u) (nGot == 1 && !strcmp(got.url, u))
#define DUBBED "http://127.0.0.1:1/t/1/trailer.m3u8"
#define GO(lq) trailer_find("tt0000042", NULL, lq, cb, NULL)

int main(void) {
  /* dubbed: it plays, IMDb's kept under it */
  fresh(); GO(1); drain(); CK(IS(DUBBED) && !strcmp(got.source, "apple") && strstr(served, "it.m3u8") && !strcmp(got.down[0], "https://imdb/en1080.mp4") && !strcmp(got.down[1], "https://imdb/en480.mp4") && !strcmp(got.alt, "https://imdb/best/v.m3u8")); CK(!jobs);
  nGot = 0; asked = 0; GO(1); drain(); CK(IS(DUBBED) && !asked);                                   /* again: what is kept */
  nGot = 0; GO(0); drain(); CK(IS(DUBBED) && !strcmp(got.alt, "https://imdb/best/v.m3u8") && !got.down[0][0] && !got.nsubs); /* the title page's */
  nGot = 0; l1 = "eng"; asked = amAsks = 0; GO(1); drain(); CK(IS("https://imdb/en1080.mp4") && !amAsks); /* another choice: never the last one's answer */
  /* the page first, IMDb after; and the other way round */
  fresh(); GO(1); let("cinemeta"); let("cinemeta"); let("trailer-pages"); let("tv.apple"); let("itunes"); trailer_tick(); CK(!nGot); drain(); CK(IS(DUBBED));
  fresh(); GO(1); let("cinemeta"); let("cinemeta"); let("graphql"); trailer_tick(); CK(!nGot); drain(); CK(IS(DUBBED)); CK(!jobs);
  /* IMDb has nothing: still dubbed */
  fresh(); imdb = "{\"data\":{\"title\":{}}}"; GO(1); drain(); CK(IS(DUBBED) && !got.down[0][0] && !got.alt[0]);
  /* not dubbed there: English, though the original is IMDb's best */
  fresh(); master = "#EXTM3U\n#EXT-X-MEDIA:TYPE=AUDIO,LANGUAGE=\"en-US\",GROUP-ID=\"a\",URI=\"https://v/en.m3u8\"\n#EXT-X-STREAM-INF:BANDWIDTH=5000000,CODECS=\"avc1.640028,mp4a.40.2\",AUDIO=\"a\",RESOLUTION=1920x800\nhttps://v/p.m3u8\n";
  imdb = IMDB(VID("Official Trailer", "ja", "ja") "," VID("Trailer", "en", "en")); GO(1); drain(); CK(IS("https://imdb/en1080.mp4") && !strcmp(got.alt, "https://imdb/best/v.m3u8"));
  l2 = "orig"; nGot = 0; GO(1); drain(); CK(IS("https://imdb/ja1080.mp4"));
  l2 = "none"; l3 = "none"; nGot = 0; GO(1); drain(); CK(IS("https://imdb/ja1080.mp4"));           /* none of them: whatever there is */
  l1 = "jpn"; nGot = 0; GO(1); drain(); CK(IS("https://imdb/ja1080.mp4"));
  /* two pages one after the other */
  fresh(); l2 = "fre"; master = "#EXTM3U\n#EXT-X-MEDIA:TYPE=AUDIO,LANGUAGE=\"fr-FR\",GROUP-ID=\"a\",URI=\"https://v/fr.m3u8\"\n#EXT-X-STREAM-INF:BANDWIDTH=5000000,CODECS=\"avc1.640028,mp4a.40.2\",AUDIO=\"a\",RESOLUTION=1920x800\nhttps://v/p.m3u8\n"; GO(1); drain(); CK(IS(DUBBED) && strstr(served, "fr.m3u8"));
  /* no such title there, a series, a title without a page, a broken answer: IMDb's; a real "none" is kept */
  fresh(); ids = "tt0000042 m ab1 defr\n"; GO(1); drain(); CK(IS("https://imdb/en1080.mp4")); /* not in that country */
  fresh(); ids = "tt0000042 s ab2 frit"; GO(1); drain(); CK(IS(DUBBED));
  fresh(); ids = "tt0000042 m ../../x it\n"; GO(1); drain(); CK(IS("https://imdb/en1080.mp4"));
  fresh(); ids = "<html>"; GO(1); drain(); CK(IS("https://imdb/en1080.mp4")); fresh(); page = NULL; GO(1); drain(); CK(IS("https://imdb/en1080.mp4")); fresh(); master = NULL; GO(1); drain(); CK(IS("https://imdb/en1080.mp4"));
  /* its page too slow: IMDb's after 14 s, and the late answer changes nothing */
  fresh(); GO(1); let("cinemeta"); let("cinemeta"); let("graphql"); clockNow += 13; trailer_tick(); CK(!nGot); clockNow += 2; trailer_tick(); let("imdb/"); trailer_tick(); CK(IS("https://imdb/en1080.mp4")); drain(); CK(nGot == 1 && !jobs);
  /* not under its IMDb id: by its name in the list, the page of that year and director and not the other one's */
#define YEAR(y, d) "\"datePublished\": \"" y "-07-17\", \"director\": [{\"name\": \"" d "\"}], "
#define SHELF "\"id\":\"uts.col.Trailers.1\",\"items\":[{\"hlsUrl\":\"https://play.itunes.apple.com/p.m3u8?cc=IT\"}]"
#define BYNAME() (fresh(), ids = "", meta = "{\"meta\":{\"name\":\"Odyssey\",\"releaseInfo\":\"2026\",\"director\":[\"Christopher Nolan\"]}}", list = "odyssey m no1 frit\nodyssey m ab1 deit\n", page2 = "{" YEAR("2016", "Someone Else") SHELF "}", page = "{" YEAR("2026", "Christopher Nolan") SHELF "}")
  BYNAME(); GO(1); drain(); CK(IS(DUBBED) && nList == 1 && amAsks == 4); nGot = asked = 0; GO(1); drain(); CK(IS(DUBBED) && !asked); nGot = 0; nList = amAsks = 0; GO(0); drain(); CK(IS(DUBBED) && !nList && amAsks == 1); CK(!jobs);
  BYNAME(); list = "odysseys m ab1 it\n"; GO(1); drain(); CK(IS("https://imdb/en1080.mp4") && nList == 1); nGot = amAsks = 0; memo_del(trCache, "tt0000042|it,en,orig|1|"); GO(1); drain(); CK(IS("https://imdb/en1080.mp4") && !amAsks); /* nothing of that name: kept */
  BYNAME(); page = page2; GO(1); drain(); CK(IS("https://imdb/en1080.mp4") && nList == 1); nGot = nList = 0; memo_del(trCache, "tt0000042|it,en,orig|1|"); GO(1); drain(); CK(IS("https://imdb/en1080.mp4") && !nList); /* none is it: kept */
  BYNAME(); list = "odyssey m ab1 defr\n"; GO(1); drain(); CK(IS("https://imdb/en1080.mp4") && nList == 1);                                                   /* not in that country */
  BYNAME(); list = NULL; GO(1); drain(); CK(IS("https://imdb/en1080.mp4")); nGot = 0; list = "odyssey m ab1 it\n"; GO(1); drain(); CK(IS(DUBBED));                /* the list did not come: asked again the next time */
  BYNAME(); meta = "{\"meta\":{\"name\":\"\\u5343\",\"releaseInfo\":\"2026\"}}"; GO(1); drain(); CK(IS("https://imdb/en1080.mp4") && !nList && !jobs);
  /* the list did not answer: asked once more; then by its name; and never kept as "none" */
  { fresh(); const char *ok = ids; ids = NULL; GO(1); let("cinemeta"); let("cinemeta"); let("graphql"); let("trailer-pages"); trailer_tick(); CK(amAsks == 1 && !nGot); clockNow += 1.3; trailer_tick(); ids = ok; drain(); CK(IS(DUBBED) && !jobs); }
  BYNAME(); ids = NULL; GO(1); drain(); CK(IS(DUBBED) && nList == 1);
  { fresh(); const char *ok = ids; ids = NULL; GO(1); drain(); CK(IS("https://imdb/en1080.mp4") && !jobs); ids = ok; nGot = 0; GO(1); drain(); CK(IS(DUBBED)); }
  { fresh(); ids = NULL; unsigned k = GO(1); let(""); let(""); let(""); trailer_cancel(k); drain(); CK(!nGot && !jobs); }
  /* an English app: as it always was, nobody else asked */
  fresh(); ui = "en"; imdb = IMDB(VID("Official Trailer", "ja", "ja") "," VID("Trailer", "en", "en")); GO(1); drain(); CK(IS("https://imdb/ja1080.mp4") && !amAsks);
  /* one language alone: its page, else IMDb's in it, never another; what each is in is said */
#define ONE(l) (nGot = 0, trailer_find_lang("tt0000042", l, cb, NULL))
  fresh(); GO(1); drain(); CK(!strcmp(got.lang, "it")); fresh(); imdb = IMDB(VID("Trailer", "en-US", "en")); ids = ""; GO(1); drain(); CK(!strcmp(got.lang, "en"));
  fresh(); ONE("it"); drain(); CK(IS(DUBBED) && !strcmp(got.lang, "it") && !jobs); asked = 0; ONE("it"); drain(); CK(IS(DUBBED) && !asked);
  fresh(); ONE("en"); drain(); CK(IS("https://imdb/best/v.m3u8") && !strcmp(got.lang, "en") && !strcmp(got.alt, "https://imdb/en1080.mp4")); /* (no page there: IMDb's, its stream first) */
  fresh(); ONE("ja"); drain(); CK(nGot == 1 && gotErr[0] && !jobs);                                    /* none in it: none */
  fresh(); imdb = IMDB(VID("Official Trailer", "en", "en") "," VID("Trailer", "ja", "ja")); ONE("ja"); drain(); CK(nGot == 1 && !strcmp(got.lang, "ja") && !strcmp(got.alt, "https://imdb/ja1080.mp4"));
  fresh(); ONE("ru"); drain(); CK(nGot == 1 && gotErr[0] && !amAsks && !jobs);                           /* no store speaks it */
  fresh(); ONE("it"); let("trailer-pages"); let("tv.apple"); let("itunes"); trailer_tick(); CK(IS(DUBBED)); drain(); CK(nGot == 1 && !jobs); /* its page is enough: IMDb is not waited for */
  fresh(); imdb = NULL; ids = NULL; ONE("it"); drain(); CK(nGot == 1 && gotErr[0] && !jobs);
  fresh(); { unsigned k = ONE("it"); let("trailer-pages"); trailer_cancel(k); drain(); CK(!nGot && !jobs); }
  { static char o[9]; fresh(); ids = "tt0000042 m ab1 frit\ntt0000042 o ja\n"; trailer_orig_lang("tt0000042", orig_cb, o); CK(!o[0]); drain(); let(""); CK(!strcmp(o, "+ja")); o[0] = 0; ids = NULL; trailer_orig_lang("tt0000042", orig_cb, o); let(""); CK(!strcmp(o, "+")); }
  /* let go half-way; nothing at all */
  fresh(); { unsigned k = GO(1); let("cinemeta"); trailer_cancel(k); drain(); CK(!nGot && !jobs); }
  fresh(); imdb = "{\"data\":{\"title\":{}}}"; ids = ""; GO(1); drain(); CK(nGot == 1 && gotErr[0]); CK(!jobs);
  fresh(); printf("trailerfind: %d checks, %d failed\n", n, bad); return bad != 0;
}
