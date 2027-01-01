#include "core/trailer.h"
#include "core/net.h"
#include "core/json.h"
#include "core/best.h"
#include "core/hproxy.h"
#include "core/i18n.h"
#include "core/store.h"
#include "core/trlang.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

/* YouTube extraction is dead in waves (every Piped mirror answers "Sign in to confirm you're not a bot",
   Innertube wants tokens), while IMDb hosts its own trailers on its CDN and every title shown already has an
   IMDb id: IMDb first, YouTube only as the fallback. IMDb's signed URLs live about two days. */
#define IMDB_GQL "https://api.graphql.imdb.com/"
#define YT_VER "20.10.38"
#define YT_UA "com.google.android.youtube/" YT_VER " (Linux; U; Android 14)"
#define WEB_UA "Mozilla/5.0 (Web0S; Linux) StremioOrigin"
static const char *PIPED[] = { "https://api.piped.private.coffee", "https://pipedapi.kavin.rocks", "https://pipedapi.ducks.party",
                               "https://pipedapi.reallyaweso.me", "https://pipedapi.adminforge.de" };
#define NPIPED 5
static int pipedGood = -1; static double pipedBad[NPIPED]; /* the mirror that worked last; failures cool down 3 min */
static int noImdb = -1;                                     /* SB_TRAILER_NOIMDB=1: tests the YouTube fallback */

static double now_s(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
static void cpy(char *d, size_t cap, const char *s) { snprintf(d, cap, "%s", s ? s : ""); }

/* ---- small caches: a key, when, and a JSON value (owned) ------------------------------------- */
#define MEMO_N 24
typedef struct { char key[232]; double at; cJSON *v; } Memo;
static Memo imdbCache[MEMO_N], imdbFail[MEMO_N], ytCache[MEMO_N], ytFail[MEMO_N], ytCap[MEMO_N], cineYt[MEMO_N], trCache[MEMO_N], amIds[MEMO_N], amUrls[MEMO_N], amMeta[MEMO_N];
static cJSON *memo_get(Memo *m, const char *key, double maxAge) {
  double t = now_s();
  for (int i = 0; i < MEMO_N; i++) if (m[i].v && !strcmp(m[i].key, key)) return t - m[i].at < maxAge ? m[i].v : NULL;
  return NULL;
}
static void memo_put(Memo *m, const char *key, cJSON *v) {
  int k = -1; for (int i = 0; i < MEMO_N && k < 0; i++) if (m[i].v && !strcmp(m[i].key, key)) k = i;
  for (int i = 0; i < MEMO_N && k < 0; i++) if (!m[i].v) k = i;
  if (k < 0) { k = 0; for (int i = 1; i < MEMO_N; i++) if (m[i].at < m[k].at) k = i; }
  cJSON_Delete(m[k].v); cpy(m[k].key, sizeof m[k].key, key); m[k].at = now_s(); m[k].v = v;
}
static void memo_del(Memo *m, const char *key) { for (int i = 0; i < MEMO_N; i++) if (m[i].v && !strcmp(m[i].key, key)) { cJSON_Delete(m[i].v); m[i].v = NULL; } }

/* ---- languages --------------------------------------------------------------------------------- */
static const char *LANGS[][2] = { { "eng", "English" }, { "spa", "Spanish" }, { "fre", "French" }, { "fra", "French" }, { "ger", "German" }, { "deu", "German" },
  { "ita", "Italian" }, { "por", "Portuguese" }, { "rus", "Russian" }, { "ara", "Arabic" }, { "dut", "Dutch" }, { "nld", "Dutch" }, { "pol", "Polish" },
  { "tur", "Turkish" }, { "swe", "Swedish" }, { "rum", "Romanian" }, { "ron", "Romanian" }, { "gre", "Greek" }, { "heb", "Hebrew" }, { "hin", "Hindi" },
  { "kor", "Korean" }, { "jpn", "Japanese" }, { "chi", "Chinese" }, { "zho", "Chinese" }, { "cze", "Czech" }, { "dan", "Danish" }, { "fin", "Finnish" },
  { "nor", "Norwegian" }, { "hun", "Hungarian" }, { "bul", "Bulgarian" }, { "ukr", "Ukrainian" }, { "srp", "Serbian" }, { "hrv", "Croatian" },
  { "slo", "Slovak" }, { "slv", "Slovenian" }, { "spl", "Spanish (LA)" }, { "pob", "Portuguese (BR)" } };
static int lower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
/* a caption's language: the "/en-US-…" part of its URL, else its display name, else English */
static void guess_lang(const char *name, const char *url, char *out) {
  static const char *two[][2] = { { "en", "eng" }, { "es", "spa" }, { "fr", "fre" }, { "de", "ger" }, { "it", "ita" }, { "pt", "por" }, { "ru", "rus" },
    { "ar", "ara" }, { "nl", "dut" }, { "pl", "pol" }, { "tr", "tur" }, { "sv", "swe" }, { "ro", "rum" }, { "el", "gre" }, { "he", "heb" },
    { "hi", "hin" }, { "ko", "kor" }, { "ja", "jpn" }, { "zh", "chi" },
    { "hu", "hun" }, { "cs", "cze" }, { "sk", "slo" }, { "uk", "ukr" }, { "bg", "bul" }, { "sr", "srp" }, { "hr", "hrv" }, { "da", "dan" }, { "no", "nor" },
    { "nb", "nor" }, { "fi", "fin" }, { "id", "ind" }, { "vi", "vie" }, { "fa", "per" } };
  for (const char *p = url ? strchr(url, '/') : NULL; p; p = strchr(p + 1, '/')) {
    int n = 0; while (n < 3 && lower(p[1 + n]) >= 'a' && lower(p[1 + n]) <= 'z') n++;
    for (int k = n; k >= 2; k--) { char c = p[1 + k]; if (c != '-' && c != '_') continue;
      char code[4] = { 0 }; for (int i = 0; i < k; i++) code[i] = (char)lower(p[1 + i]);
      for (size_t i = 0; i < sizeof two / sizeof two[0]; i++) if (!strcmp(code, two[i][0])) { strcpy(out, two[i][1]); return; }
      if (k == 3) { strcpy(out, code); return; }
      goto byname; } /* the first match decides, as the pattern would */
  }
byname:
  for (size_t i = 0; name && i < sizeof LANGS / sizeof LANGS[0]; i++) if (!strcasecmp(name, LANGS[i][1])) { strcpy(out, LANGS[i][0]); return; }
  strcpy(out, "eng");
}

static int valid_yt(const char *s) {
  size_t n = strlen(s); if (n < 6 || n > 16) return 0;
  for (size_t i = 0; i < n; i++) { char c = s[i]; if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-')) return 0; }
  return 1;
}
static int valid_tt(const char *s, int minD, int maxD) {
  if (!s || s[0] != 't' || s[1] != 't') return 0; int n = 0; for (const char *p = s + 2; *p; p++, n++) if (*p < '0' || *p > '9') return 0;
  return n >= minD && n <= maxD;
}
static int is_yt_host(const char *url) {
  const char *h = strstr(url, "://"); if (!h) return 0; h += 3; const char *e = h + strcspn(h, "/:?#"); size_t n = (size_t)(e - h);
  static const char *d[] = { "youtube.com", "googlevideo.com", "ytimg.com" };
  for (int i = 0; i < 3; i++) { size_t l = strlen(d[i]); if (n >= l && !strncasecmp(e - l, d[i], l) && (n == l || e[-(long)l - 1] == '.')) return 1; }
  return 0;
}

/* ---- jobs: one trailer_find each; they live while any request or timer still points at them ---- */
typedef struct Job {
  unsigned tok; int lq, cancelled, sent, refs; char imdb[24], key[232];
  char yt[8][20]; int nyt;
  TrailerCb cb; void *ud;
  double deadline;
  cJSON *out; int deliver;           /* the answer, handed over on the next tick when it came at once */
  int got; cJSON *imdbList, *caps;   /* IMDb and the captioned YouTube cuts, asked side by side */
  int imdbTry; double imdbRetryAt;
  int capsLeft, capsFired; double capsCapAt;
  int cineTi;
  int only; /* that one language or nothing (trailer_find_lang) */
  char want[TRL_MAX][8]; int nwant, wi;             /* the languages chosen in Settings, in order (none: IMDb's best, as it is), and the one looked for now */
  int amSt; unsigned amGen; double amBy; int amSoft; void *amAgain; double amAgainAt; char *own; /* its Apple TV page in that language: AM_*, this ask, until when; something did not answer (the next time may do better); the ask to repeat, and when; the playlist made of it */
  struct Job *next;
} Job;
static Job *jobs; static unsigned nextTok = 1;
static void job_unref(Job *j) {
  if (--j->refs > 0) return;
  for (Job **pp = &jobs; *pp; pp = &(*pp)->next) if (*pp == j) { *pp = j->next; break; }
  cJSON_Delete(j->imdbList); cJSON_Delete(j->caps); cJSON_Delete(j->out); free(j->own); free(j);
}
static void deliver(Job *j) {
  cJSON *o = j->out; j->out = NULL; j->deliver = 0;
  if (j->cancelled || !j->cb) { cJSON_Delete(o); return; }
  const char *url = js_str(o, "url", ""), *own = js_str(o, "own", ""); char local[128] = "";
  if (*own) hproxy_text("trailer.m3u8", own, local, sizeof local);
  if (!*url && !local[0]) { j->cb(NULL, js_str(o, "err", "unavailable"), j->ud); cJSON_Delete(o); return; }
  Trailer *t = calloc(1, sizeof *t); const char *hls = js_str(o, "hls", "");
  /* HLS when IMDb has it: its MP4s mark too few keyframes for the TV to seek; the background trailer keeps an MP4 (bg_order) */
  if (local[0]) { cpy(t->url, sizeof t->url, local); cpy(t->mime, sizeof t->mime, "application/x-mpegurl"); cpy(t->alt, sizeof t->alt, *hls ? hls : url); }
  else if (*hls && !j->lq) { cpy(t->url, sizeof t->url, hls); cpy(t->alt, sizeof t->alt, url); cpy(t->mime, sizeof t->mime, "application/x-mpegurl"); }
  else { cpy(t->url, sizeof t->url, url); cpy(t->mime, sizeof t->mime, "video/mp4"); if (j->lq) cpy(t->alt, sizeof t->alt, hls); }
  if (j->lq) { int n = 0; if (local[0] && *url) cpy(t->down[n++], sizeof t->down[0], url); /* (IMDb's own when the dubbed one fails) */ const cJSON *d; cJSON_ArrayForEach(d, js_arr(o, "down")) if (n < 2 && cJSON_IsString(d) && *d->valuestring) cpy(t->down[n++], sizeof t->down[0], d->valuestring); }
  cpy(t->name, sizeof t->name, js_str(o, "name", "Trailer")); t->runtime = (int)js_num(o, "runtime", 0); cpy(t->source, sizeof t->source, js_str(o, "source", "")); cpy(t->lang, sizeof t->lang, trl_tag(js_str(o, "lang", "")));
  const cJSON *s; cJSON_ArrayForEach(s, js_arr(o, "subs")) { if (t->nsubs >= TRAILER_MAX_SUBS) break; TrailerSub *d = &t->subs[t->nsubs++];
    cpy(d->url, sizeof d->url, js_str(s, "url", "")); cpy(d->lang, sizeof d->lang, js_str(s, "lang", "eng")); cpy(d->name, sizeof d->name, js_str(s, "name", "English")); cpy(d->kind, sizeof d->kind, js_str(s, "kind", "srt")); }
  j->cb(t, NULL, j->ud); free(t); cJSON_Delete(o);
}
static void send(Job *j, cJSON *o) {
  if (j->sent) { cJSON_Delete(o); return; }
  j->sent = 1;
  if (*js_str(o, "own", "") || (*js_str(o, "url", "") && !j->amSoft)) memo_put(trCache, j->key, cJSON_Duplicate(o, 1)); /* pressing Trailer again is instant */
  fprintf(stderr, "[trailer] %s -> %s %s\n", j->imdb[0] ? j->imdb : (j->nyt ? j->yt[0] : "?"), js_str(o, "source", js_str(o, "err", "")), js_str(o, "name", ""));
  j->out = o; j->deliver = 1; j->refs++; /* delivered on the next tick: never inside trailer_find */
}

/* ---- the best variant of an HLS master ----------------------------------------------------------- */
/* IMDb's masters list 360p first and the TV starts on the first variant (blurry for seconds, sometimes for
   good): the player gets the best variant's own playlist, resolution first, then bitrate */
static void resolve_url(const char *base, const char *rel, char *out, size_t cap) {
  if (!strncmp(rel, "http://", 7) || !strncmp(rel, "https://", 8)) { cpy(out, cap, rel); return; }
  const char *sch = strstr(base, "://"); if (!sch) { cpy(out, cap, rel); return; }
  if (!strncmp(rel, "//", 2)) { snprintf(out, cap, "%.*s:%s", (int)(sch - base), base, rel); return; }
  const char *host = sch + 3, *path = host + strcspn(host, "/?#");
  if (rel[0] == '/') { snprintf(out, cap, "%.*s%s", (int)(path - base), base, rel); return; }
  const char *q = path + strcspn(path, "?#"), *slash = q; while (slash > path && slash[-1] != '/') slash--;
  if (slash == path) snprintf(out, cap, "%.*s/%s", (int)(path - base), base, rel);
  else snprintf(out, cap, "%.*s%s", (int)(slash - base), base, rel);
}
static int hls_top(const char *master, const char *txt, char *out, size_t cap) {
  double best = -1; out[0] = 0; const char *p = txt;
  while (p && *p) {
    const char *e = p + strcspn(p, "\r\n");
    if (!strncmp(p, "#EXT-X-STREAM-INF:", 18)) {
      char attrs[512]; snprintf(attrs, sizeof attrs, "%.*s", (int)(e - p - 18), p + 18);
      double bw = 0; long rw = 0, rh = 0; char *b = attrs;
      for (char *a = attrs; *a; a++) if ((a == attrs || a[-1] == ',') && !strncmp(a, "BANDWIDTH=", 10)) { bw = atof(a + 10); break; }
      if ((b = strstr(attrs, "RESOLUTION="))) sscanf(b + 11, "%ldx%ld", &rw, &rh);
      const char *n = e; char nx[1024] = "";
      while (*n) { n += strspn(n, "\r\n"); const char *ne = n + strcspn(n, "\r\n"); const char *s = n; while (s < ne && (*s == ' ' || *s == '\t')) s++;
        if (s < ne && *s != '#') { const char *t = ne; while (t > s && (t[-1] == ' ' || t[-1] == '\t')) t--; snprintf(nx, sizeof nx, "%.*s", (int)(t - s), s); break; } n = ne; }
      double score = (double)rw * rh * 1e5 + bw / 1000;
      if (nx[0] && score > best) { best = score; resolve_url(master, nx, out, cap); }
    }
    p = *e ? e + 1 : NULL;
  }
  return out[0] != 0;
}
typedef struct { Job *j; cJSON *o; } HlsReq;
static void on_hls(int st, const unsigned char *body, size_t len, void *ud) {
  HlsReq *r = ud; char top[2048] = "";
  if (st >= 200 && st < 300 && hls_top(js_str(r->o, "hls", ""), (const char *)body, top, sizeof top)) {
    cJSON_AddStringToObject(r->o, "master", js_str(r->o, "hls", "")); cJSON_ReplaceItemInObjectCaseSensitive(r->o, "hls", cJSON_CreateString(top)); }
  send(r->j, r->o); job_unref(r->j); free(r);
}
static void reply(Job *j, cJSON *o) {
  if (j->sent) { cJSON_Delete(o); return; }
  if (*js_str(o, "hls", "")) { HlsReq *r = malloc(sizeof *r); r->j = j; r->o = o; j->refs++;
    net_get_timeout(js_str(o, "hls", ""), j->lq ? 2500 : 4000, on_hls, r); return; } /* (the background trailer plays its MP4: the stream is for the player, should it be opened full screen and sought in) */
  send(j, o);
}

/* ---- YouTube: Innertube's Android client, then Piped mirrors ------------------------------------- */
typedef void (*YtCb)(cJSON *res, void *ud);  /* res: {lo, hi, len, subs} (owned by the callee) or NULL */
typedef struct { char vid[20]; YtCb cb; void *ud; int k, order[NPIPED], n; } YtReq;
static void on_innertube(int st, const unsigned char *body, size_t len, void *ud) {
  YtReq *r = ud; cJSON *j = st > 0 ? net_json(body) : NULL, *out = NULL;
  if (j) {
    const char *lo = "", *hi = ""; const cJSON *f;
    cJSON_ArrayForEach(f, js_arr(js_obj(j, "streamingData"), "formats")) {
      const char *u = js_str(f, "url", ""); if (!*u || strncmp(js_str(f, "mimeType", ""), "video/mp4", 9)) continue;
      int itag = (int)js_num(f, "itag", 0);
      if (itag == 22) hi = u; else if (itag == 18) lo = u; else if (!*lo) lo = u;
    }
    cJSON *subs = cJSON_CreateArray(); const cJSON *c;
    cJSON_ArrayForEach(c, js_arr(js_obj(js_obj(j, "captions"), "playerCaptionsTracklistRenderer"), "captionTracks")) {
      const char *bu = js_str(c, "baseUrl", ""); if (!*bu) continue;
      const cJSON *nm = js_obj(c, "name"), *runs = js_arr(nm, "runs"), *r0 = runs ? cJSON_GetArrayItem(runs, 0) : NULL;
      const char *snm = js_str(r0, "text", js_str(nm, "simpleText", "English")); if (!*snm) snm = "English";
      char lc[16]; cpy(lc, sizeof lc, js_str(c, "languageCode", "")); for (char *q = lc; *q; q++) *q = (char)lower(*q);
      char lang[8]; if (!strcmp(lc, "en")) strcpy(lang, "eng"); else if (strlen(lc) == 2) guess_lang(snm, "", lang); else cpy(lang, sizeof lang, lc);
      cJSON *s = cJSON_CreateObject(); cJSON_AddStringToObject(s, "name", snm); cJSON_AddStringToObject(s, "lang", lang); cJSON_AddStringToObject(s, "url", bu); cJSON_AddStringToObject(s, "kind", "timedtext");
      cJSON_AddItemToArray(subs, s);
    }
    if (*lo || *hi || cJSON_GetArraySize(subs)) {
      out = cJSON_CreateObject(); cJSON_AddStringToObject(out, "lo", lo); cJSON_AddStringToObject(out, "hi", hi);
      cJSON_AddNumberToObject(out, "len", js_numstr(js_obj(j, "videoDetails"), "lengthSeconds", 0)); /* to match it against IMDb's cuts */
      cJSON_AddItemToObject(out, "subs", subs);
    } else cJSON_Delete(subs);
    net_json_free(j);
  }
  r->cb(out, r->ud); free(r);
}
static void yt_innertube(const char *vid, YtCb cb, void *ud) {
  YtReq *r = calloc(1, sizeof *r); cpy(r->vid, sizeof r->vid, vid); r->cb = cb; r->ud = ud;
  char body[512]; snprintf(body, sizeof body, "{\"videoId\":\"%s\",\"context\":{\"client\":{\"clientName\":\"ANDROID\",\"clientVersion\":\"" YT_VER "\",\"androidSdkVersion\":34,\"hl\":\"en\",\"gl\":\"US\"}},\"contentCheckOk\":true,\"racyCheckOk\":true}", vid);
  net_post_hdr_t("https://www.youtube.com/youtubei/v1/player?prettyPrint=false", body, "application/json",
                 "User-Agent: " YT_UA "\nX-Youtube-Client-Name: 3\nX-Youtube-Client-Version: " YT_VER, 10000, on_innertube, r);
}
static void piped_try(YtReq *r);
static void on_piped(int st, const unsigned char *body, size_t len, void *ud) {
  YtReq *r = ud; int ii = r->order[r->k]; cJSON *j = st > 0 ? net_json(body) : NULL;
  const char *lo = "", *hi = ""; int hiQ = 0; const cJSON *v;
  cJSON_ArrayForEach(v, js_arr(j, "videoStreams")) {
    if (js_bool(v, "videoOnly", 0) || !*js_str(v, "url", "") || strncmp(js_str(v, "mimeType", ""), "video/mp4", 9)) continue;
    int q = atoi(js_str(v, "quality", "0"));
    if (q >= 480) { if (q > hiQ) { hi = js_str(v, "url", ""); hiQ = q; } } else if (!*lo) lo = js_str(v, "url", ""); /* (the sharpest one at 480 or more, whatever the list's order) */
  }
  if (*lo || *hi) {
    cJSON *out = cJSON_CreateObject(); cJSON_AddStringToObject(out, "lo", lo); cJSON_AddStringToObject(out, "hi", hi); cJSON_AddItemToObject(out, "subs", cJSON_CreateArray());
    pipedGood = ii; pipedBad[ii] = 0; fprintf(stderr, "[yt] piped ok via %s\n", PIPED[ii]);
    net_json_free(j); r->cb(out, r->ud); free(r); return;
  }
  if (!j) pipedBad[ii] = now_s(); /* network or parse failure: this mirror cools down */
  net_json_free(j); r->k++; piped_try(r);
}
static void piped_try(YtReq *r) {
  if (r->k >= r->n) { r->cb(NULL, r->ud); free(r); return; }
  char u[256]; snprintf(u, sizeof u, "%s/streams/%s", PIPED[r->order[r->k]], r->vid);
  net_get_hdr(u, "User-Agent: " WEB_UA "\nAccept: */*", on_piped, r);
}
static void yt_piped(const char *vid, YtCb cb, void *ud) {
  YtReq *r = calloc(1, sizeof *r); cpy(r->vid, sizeof r->vid, vid); r->cb = cb; r->ud = ud;
  double t = now_s(); int fresh[NPIPED], nf = 0, cool[NPIPED], nc = 0; /* throttled mirrors only as a last resort */
#define PUSH(i) do { if (pipedBad[i] && t - pipedBad[i] < 180) cool[nc++] = (i); else fresh[nf++] = (i); } while (0)
  if (pipedGood >= 0) PUSH(pipedGood);
  for (int i = 0; i < NPIPED; i++) if (i != pipedGood) PUSH(i);
#undef PUSH
  for (int i = 0; i < nf; i++) r->order[r->n++] = fresh[i];
  for (int i = 0; i < nc; i++) r->order[r->n++] = cool[i];
  piped_try(r);
}
/* one YouTube video: the low or high MP4 (cached 2 h; a dead one is left alone for 3 min) */
typedef void (*YtUrlCb)(Job *j, const char *url, const char *err);
typedef struct { Job *j; char vid[20]; YtUrlCb cb; } YtRes;
/* the background trailer: the sharpest MP4 there is (1080p, else 720p, else 480p), the low one first only on a connection
   measured slow (under 8 Mb/s: Settings, the best stream); the TV decodes the picture itself, the cost is the download */
static int bg_slow(void) { double m = best_net_mbps(); return m > 0 && m < 8; }
static const char *yt_pick(const cJSON *c, int lq) {
  const char *lo = js_str(c, "lo", ""), *hi = js_str(c, "hi", "");
  return lq && bg_slow() ? (*lo ? lo : hi) : (*hi ? hi : lo);
}
static void yt_res_done(YtRes *r, cJSON *res) {
  if (res) { const char *u = yt_pick(res, r->j->lq); memo_put(ytCache, r->vid, res); r->cb(r->j, u, *u ? "" : "no format"); }
  else { memo_put(ytFail, r->vid, cJSON_CreateTrue()); fprintf(stderr, "[yt] %s unresolved\n", r->vid); r->cb(r->j, "", "unavailable"); }
  job_unref(r->j); free(r);
}
static void on_res_piped(cJSON *res, void *ud) { yt_res_done(ud, res); }
static void on_res_inner(cJSON *res, void *ud) { YtRes *r = ud; if (res) yt_res_done(r, res); else yt_piped(r->vid, on_res_piped, r); }
static void yt_resolve(Job *j, const char *vid, YtUrlCb cb) {
  if (!valid_yt(vid)) { cb(j, "", "bad id"); return; }
  const cJSON *c = memo_get(ytCache, vid, 2 * 3600);
  if (c) { const char *u = yt_pick(c, j->lq); cb(j, u, *u ? "" : "no format"); return; }
  if (memo_get(ytFail, vid, 180)) { cb(j, "", "unavailable"); return; } /* mirror outages recover: asked again after 3 min */
  YtRes *r = calloc(1, sizeof *r); r->j = j; j->refs++; cpy(r->vid, sizeof r->vid, vid); r->cb = cb;
  yt_innertube(vid, on_res_inner, r);
}

/* ---- IMDb ----------------------------------------------------------------------------------------- */
static int score(const cJSON *v) {
  const char *nm = js_str(v, "name", ""); int run = (int)js_num(v, "run", 0);
  char low[256]; size_t i = 0; for (; nm[i] && i < sizeof low - 1; i++) low[i] = (char)lower(nm[i]); low[i] = 0;
  return (js_bool(v, "trailer", 0) ? 100 : 0) + (strstr(low, "official") ? 20 : 0) + (strstr(low, "trailer") ? 10 : 0) + (run >= 50 ? 5 : 0) + (cJSON_GetArraySize(js_arr(v, "subs")) ? 15 : 0);
}
/* the videos worth playing, best first: real trailers, "official" ones, captions, a sane length (no 15 s teasers) */
static cJSON *imdb_list(const cJSON *j) {
  const cJSON *e; cJSON *list = cJSON_CreateArray();
  cJSON_ArrayForEach(e, js_arr(js_obj(js_obj(js_obj(j, "data"), "title"), "primaryVideos"), "edges")) {
    const cJSON *n = js_obj(e, "node"); if (!n) continue;
    const char *ct = js_str(js_obj(n, "contentType"), "id", "");
    cJSON *v = cJSON_CreateObject(), *subs = cJSON_CreateArray(); const cJSON *t;
    cJSON_ArrayForEach(t, js_arr(n, "timedTextTracks")) {
      const char *u = js_str(t, "url", ""); if (!*u) continue;
      const char *snm = js_str(js_obj(t, "displayName"), "value", "English"); char lang[8]; guess_lang(snm, u, lang);
      cJSON *s = cJSON_CreateObject(); cJSON_AddStringToObject(s, "name", snm); cJSON_AddStringToObject(s, "lang", lang); cJSON_AddStringToObject(s, "url", u); cJSON_AddStringToObject(s, "kind", "srt");
      cJSON_AddItemToArray(subs, s);
    }
    const char *lo = "", *hi = "", *full = "", *hls = ""; const cJSON *pu;
    cJSON_ArrayForEach(pu, js_arr(n, "playbackURLs")) {
      const char *d = js_str(pu, "videoDefinition", ""), *m = js_str(pu, "mimeType", ""), *u = js_str(pu, "url", "");
      /* IMDb's newer MP4s mark only ~2 keyframes per trailer, so every seek restarted it; their HLS is cut in ~12 s
         segments that each start on a keyframe, and webOS plays HLS itself. HLS first, the MP4 as the fallback */
      if (!strcmp(m, "application/x-mpegurl") && *u) { hls = u; continue; }
      if (strcmp(m, "video/mp4") || !*u) continue;
      if (!strcmp(d, "DEF_480p") || (!strcmp(d, "DEF_SD") && !*lo)) lo = u;
      else if (!strcmp(d, "DEF_720p")) hi = u;
      else if (!strcmp(d, "DEF_1080p")) full = u;
      else if (!strcmp(d, "DEF_240p") && !*lo) lo = u;
    }
    cJSON_AddStringToObject(v, "name", js_str(js_obj(n, "name"), "value", "Trailer")); cJSON_AddNumberToObject(v, "run", js_num(js_obj(n, "runtime"), "value", 0));
    cJSON_AddStringToObject(v, "lang", js_str(js_obj(n, "name"), "language", "")); /* (what it is in, as IMDb says it: "en", "ja") */
    cJSON_AddBoolToObject(v, "trailer", strstr(ct, "trailer") != NULL);
    cJSON_AddStringToObject(v, "lo", lo); cJSON_AddStringToObject(v, "hi", hi); cJSON_AddStringToObject(v, "full", full); cJSON_AddStringToObject(v, "hls", hls);
    cJSON_AddItemToObject(v, "subs", subs);
    if (*lo || *hi || *full) cJSON_AddItemToArray(list, v); else cJSON_Delete(v);
  }
  /* a stable sort (at most 10) */
  int n = cJSON_GetArraySize(list); if (n < 2) return list;
  cJSON **a = malloc(n * sizeof *a); int *sc = malloc(n * sizeof *sc);
  for (int i = 0; i < n; i++) { a[i] = cJSON_DetachItemFromArray(list, 0); sc[i] = score(a[i]); }
  for (int i = 1; i < n; i++) { cJSON *x = a[i]; int s = sc[i], k = i - 1; while (k >= 0 && sc[k] < s) { a[k + 1] = a[k]; sc[k + 1] = sc[k]; k--; } a[k + 1] = x; sc[k + 1] = s; }
  for (int i = 0; i < n; i++) cJSON_AddItemToArray(list, a[i]);
  free(a); free(sc); return list;
}
static void decide(Job *j);
static void imdb_done(Job *j, cJSON *list) { j->imdbList = list; if (++j->got == 2) decide(j); }
static void imdb_ask(Job *j);
static void on_imdb(int st, const unsigned char *body, size_t len, void *ud) {
  Job *j = ud; cJSON *r = st > 0 ? net_json(body) : NULL;
  if (!r && ++j->imdbTry < 2) { j->imdbRetryAt = now_s() + 1.2; return; } /* a dropped request: asked once more (the ref stays for the retry) */
  cJSON *list = imdb_list(r); int n = cJSON_GetArraySize(list);
  if (n) { memo_put(imdbCache, j->imdb, cJSON_Duplicate(list, 1)); memo_del(imdbFail, j->imdb); }
  else if (js_obj(js_obj(r, "data"), "title")) memo_put(imdbFail, j->imdb, cJSON_CreateTrue()); /* a real "no videos", not a failed request */
  fprintf(stderr, "[trailer] imdb %s -> %d video(s)%s%s\n", j->imdb, n, n ? " best=" : "", n ? js_str(cJSON_GetArrayItem(list, 0), "name", "") : "");
  cJSON_Delete(r);
  if (!n) { cJSON_Delete(list); list = NULL; }
  imdb_done(j, list); job_unref(j);
}
static void imdb_ask(Job *j) {
  char q[512]; snprintf(q, sizeof q, "query{title(id:\"%s\"){primaryVideos(first:10){edges{node{name{value language} runtime{value} contentType{id} playbackURLs{url mimeType videoDefinition} timedTextTracks{url type displayName{value}}}}}}}", j->imdb);
  cJSON *b = cJSON_CreateObject(); cJSON_AddStringToObject(b, "query", q); char *body = cJSON_PrintUnformatted(b); cJSON_Delete(b);
  net_post_hdr_t(IMDB_GQL, body, "application/json", "x-imdb-client-name: imdb-web-next\nUser-Agent: Mozilla/5.0", 10000, on_imdb, j);
  free(body);
}
static void imdb_trailers(Job *j) {
  if (noImdb < 0) { const char *e = getenv("SB_TRAILER_NOIMDB"); noImdb = e && *e && *e != '0'; }
  if (noImdb || !valid_tt(j->imdb, 5, 10)) { imdb_done(j, NULL); return; }
  const cJSON *c = memo_get(imdbCache, j->imdb, 3 * 3600);
  if (c) { imdb_done(j, cJSON_Duplicate(c, 1)); return; }
  if (memo_get(imdbFail, j->imdb, 600)) { imdb_done(j, NULL); return; }
  j->refs++; imdb_ask(j);
}

/* ---- YouTube cuts that have captions: [{id, len, subs}] (side by side, 6 s at most, cached 1 h: the
   caption URLs are signed and expire) ----------------------------------------------------------------- */
static void caps_fin(Job *j) {
  if (j->capsFired) return; j->capsFired = 1;
  if (++j->got == 2) decide(j);
  job_unref(j); /* the 6 s timer's ref */
}
typedef struct { Job *j; char id[20]; } CapReq;
static void on_cap(cJSON *yd, void *ud) {
  CapReq *r = ud; Job *j = r->j; cJSON *v = NULL;
  if (yd && cJSON_GetArraySize(js_arr(yd, "subs")) && js_num(yd, "len", 0) > 0) {
    v = cJSON_CreateObject(); cJSON_AddStringToObject(v, "id", r->id); cJSON_AddNumberToObject(v, "len", js_num(yd, "len", 0)); cJSON_AddItemToObject(v, "subs", cJSON_Duplicate(js_arr(yd, "subs"), 1)); }
  memo_put(ytCap, r->id, v ? cJSON_Duplicate(v, 1) : cJSON_CreateNull());
  cJSON_Delete(yd);
  if (v) { if (!j->capsFired) cJSON_AddItemToArray(j->caps, v); else cJSON_Delete(v); }
  if (--j->capsLeft == 0) caps_fin(j);
  job_unref(j); free(r);
}
static void yt_captioned(Job *j) {
  int n = j->nyt < 5 ? j->nyt : 5; j->caps = cJSON_CreateArray(); j->capsLeft = n; j->capsFired = 0;
  j->refs++; j->capsCapAt = now_s() + 6;
  for (int i = 0; i < n; i++) {
    const cJSON *c = memo_get(ytCap, j->yt[i], 3600);
    if (c) { if (!cJSON_IsNull(c)) cJSON_AddItemToArray(j->caps, cJSON_Duplicate(c, 1)); j->capsLeft--; continue; }
    CapReq *r = calloc(1, sizeof *r); r->j = j; j->refs++; cpy(r->id, sizeof r->id, j->yt[i]);
    yt_innertube(j->yt[i], on_cap, r);
  }
  if (j->capsLeft == 0) caps_fin(j);
}

/* ---- the answer ------------------------------------------------------------------------------------ */
static cJSON *imdb_obj(Job *j, const cJSON *v, const cJSON *subs) {
  const char *lo = js_str(v, "lo", ""), *hi = js_str(v, "hi", ""), *full = js_str(v, "full", "");
  const char *u = j->lq && bg_slow() ? (*lo ? lo : *hi ? hi : full) : (*full ? full : *hi ? hi : lo); /* (the background trailer too: bg_slow) */
  cJSON *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "url", u); cJSON_AddStringToObject(o, "hls", js_str(v, "hls", ""));
  if (j->lq) { /* the background trailer: what is lower than the one chosen, sharpest first, to fall back to when it fails */
    cJSON *dn = cJSON_AddArrayToObject(o, "down"); const char *all[3] = { full, hi, lo }; int past = 0;
    for (int i = 0; i < 3; i++) { if (all[i] == u || (*u && !strcmp(all[i], u))) { past = 1; continue; } if (past && *all[i]) cJSON_AddItemToArray(dn, cJSON_CreateString(all[i])); } }
  cJSON_AddStringToObject(o, "name", js_str(v, "name", "Trailer")); cJSON_AddNumberToObject(o, "runtime", js_num(v, "run", 0)); cJSON_AddStringToObject(o, "source", "imdb"); cJSON_AddStringToObject(o, "lang", js_str(v, "lang", ""));
  cJSON_AddItemToObject(o, "subs", subs ? cJSON_Duplicate(subs, 1) : cJSON_CreateArray());
  return o;
}
static void imdb_reply(Job *j, const cJSON *v, const cJSON *subs) { reply(j, imdb_obj(j, v, subs)); }
static cJSON *err_obj(const char *e) { cJSON *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "err", e); return o; }
static void on_yt_url(Job *j, const char *url, const char *err) {
  if (!*url) { reply(j, err_obj(*err ? err : "unavailable")); return; }
  const cJSON *c = memo_get(ytCache, j->yt[0], 1e9), *subs = js_arr(c, "subs");
  cJSON *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "url", url); cJSON_AddStringToObject(o, "name", "Trailer"); cJSON_AddStringToObject(o, "source", "youtube");
  { const char *lo = js_str(c, "lo", ""); if (j->lq && *lo && strcmp(lo, url)) { cJSON *dn = cJSON_AddArrayToObject(o, "down"); cJSON_AddItemToArray(dn, cJSON_CreateString(lo)); } } /* (the background trailer: the low one when the high one fails) */
  cJSON_AddItemToObject(o, "subs", subs ? cJSON_Duplicate(subs, 1) : cJSON_CreateArray());
  reply(j, o);
}
static void decide_any(Job *j) {
  const cJSON *list = j->imdbList; int nl = cJSON_GetArraySize(list), nc = cJSON_GetArraySize(j->caps);
  if (nl) {
    const cJSON *v0 = cJSON_GetArrayItem(list, 0), *s0 = js_arr(v0, "subs");
    if (cJSON_GetArraySize(s0) || !nc) { imdb_reply(j, v0, s0); return; }
    /* IMDb's trailer has no captions: a YouTube cut's captions fit only the IMDb trailer of the same length (±2 s) */
    const cJSON *v;
    cJSON_ArrayForEach(v, list) {
      int run = (int)js_num(v, "run", 0); if (!js_bool(v, "trailer", 0) || !run) continue;
      const cJSON *c; cJSON_ArrayForEach(c, j->caps) { double d = run - js_num(c, "len", 0); if (d <= 2 && d >= -2) { imdb_reply(j, v, js_arr(c, "subs")); return; } }
    }
    imdb_reply(j, v0, NULL); return;
  }
  if (!j->nyt) { reply(j, err_obj("unavailable")); return; }
  yt_resolve(j, j->yt[0], on_yt_url);
}

/* ---- in the viewer's language ------------------------------------------------------------------------
   IMDb's trailers are in English, a few in the film's own language, and say which; hardly any is dubbed. The dubbed ones are
   on Apple TV's public pages, one per country, each with the trailer of that country and its sound in named lists (so the
   language is read, not guessed). Which page is the title's: a list says it (AM_LIST: made every week from what Apple publishes
   for it and from Wikidata, tools/trailer-pages), by its IMDb id; one it hasn't under that, often a new film, by its name, and
   then the page has to agree on the year and who directed it. (Wikidata itself is never asked from here: refusing or silent, it
   took the time the pages need.) Every answer is kept while the app runs, a missing one too. The choices are gone through in
   order; IMDb is asked meanwhile, and is what plays when none has one. */
enum { AM_IDLE, AM_ASK, AM_FOUND, AM_NONE };
#define AM_SECS 14.0 /* for the whole title: past it, IMDb's */
#ifndef AM_LIST
#define AM_LIST "https://raw.githubusercontent.com/TeoVecioITA/tizen/trailer-pages/v1/"
#endif
#define AM_CAND 6
typedef struct { Job *j; unsigned gen; char imdb[24], store[4], lang[8]; int show, tries, listed, meta; char cand[AM_CAND][64]; int nc, ic; } AmReq; /* listed: by its name; cand: the pages of that name, ic: the one being read */
static void lang_step(Job *j);
static void am_done(AmReq *r, int st) { Job *j = r->j; if (r->gen == j->amGen && j->amSt == AM_ASK) { j->amSt = st; fprintf(stderr, "[trailer] %s in \"%s\": %s\n", r->imdb, r->lang, st == AM_FOUND ? "its page has one" : "none on its page"); lang_step(j); } free(r); job_unref(j); }
static void am_get(AmReq *r, const char *url, int ms, NetCb cb) { net_get_timeout(url, ms, cb, r); }
static void on_am_master(int st, const unsigned char *body, size_t len, void *ud) {
  AmReq *r = ud; Job *j = r->j; char pl[8192]; int k = 0; (void)len;
  if (r->gen == j->amGen && st >= 200 && st < 300) { int slow = j->lq && bg_slow(); k = trl_playlist((const char *)body, r->lang, slow ? 1280 : 1920, slow ? 3e6 : j->lq ? 6e6 : 9e6, pl, sizeof pl); }
  if (k > 0) { free(j->own); j->own = strdup(pl); }
  am_done(r, k > 0 && j->own ? AM_FOUND : AM_NONE); }
static void am_key(const AmReq *r, char *out, size_t cap) { snprintf(out, cap, "%s|%s", r->imdb, r->store); }
static void am_cand(AmReq *r);
static void on_am_page(int st, const unsigned char *body, size_t len, void *ud) {
  AmReq *r = ud; char u[2048] = "", key[48]; (void)len; am_key(r, key, sizeof key);
  if (r->listed) { const cJSON *m = memo_get(amMeta, r->imdb, 1e9);
    if (st < 200 || st >= 300 || !trl_page_is((const char *)body, (int)js_num(m, "year", 0), js_str(m, "dir", ""))) { if (st != 404 && (st < 200 || st >= 300)) { r->tries = -1; r->j->amSoft = 1; } r->ic++; am_cand(r); return; } /* (another of that name) */
    fprintf(stderr, "[trailer] %s: its page by name, %s\n", r->imdb, r->cand[r->ic]); }
  if (st >= 200 && st < 300) { trl_page_trailer((const char *)body, u, sizeof u); memo_put(amUrls, key, cJSON_CreateString(u)); }
  else if (st == 404) memo_put(amUrls, key, cJSON_CreateString("")); /* (not in that country) */
  else r->j->amSoft = 1;
  if (u[0]) am_get(r, u, 5000, on_am_master); else am_done(r, AM_NONE); }
static int am_id_ok(const char *s) { if (strncmp(s, "umc.cmc.", 8) || !s[8] || strlen(s) > 60) return 0; for (s += 8; *s; s++) if (!((*s >= 'a' && *s <= 'z') || (*s >= '0' && *s <= '9'))) return 0; return 1; }
/* by its name: Cinemeta says the name, the year and who directed it; then the list's file with that name in it; then each page of that name */
static void am_cand(AmReq *r) { char u[200], key[48]; if (r->gen != r->j->amGen) { am_done(r, AM_NONE); return; }
  if (r->ic >= r->nc) { am_key(r, key, sizeof key); if (r->tries >= 0) memo_put(amUrls, key, cJSON_CreateString("")); /* (not when a page did not come) */ am_done(r, AM_NONE); return; }
  snprintf(u, sizeof u, "https://tv.apple.com/%s/%s/%s", r->store, js_bool(memo_get(amMeta, r->imdb, 1e9), "show", 0) ? "show" : "movie", r->cand[r->ic]); am_get(r, u, 7000, on_am_page); }
static void on_am_list(int st, const unsigned char *body, size_t len, void *ud) {
  AmReq *r = ud; const cJSON *m = memo_get(amMeta, r->imdb, 1e9); char k[82]; (void)len; if (st < 200 || st >= 300) { r->j->amSoft = 1; am_done(r, AM_NONE); return; }
  trl_key(js_str(m, "name", ""), k, sizeof k); r->nc = trl_list_find((const char *)body, k, js_bool(m, "show", 0), r->store, r->cand, AM_CAND); r->ic = 0; r->tries = 0; am_cand(r); }
static void am_list(AmReq *r);
static void on_am_meta(int st, const unsigned char *body, size_t len, void *ud) {
  AmReq *r = ud; cJSON *a = st >= 200 && st < 300 ? net_json(body) : NULL; const cJSON *m = js_obj(a, "meta"), *d; const char *name = js_str(m, "name", ""); (void)len;
  if (*name) { cJSON *o = cJSON_CreateObject(); char dir[400] = ""; cJSON_AddStringToObject(o, "name", name); cJSON_AddBoolToObject(o, "show", r->meta == 2);
    const char *y = js_str(m, "releaseInfo", ""); if (!*y) y = js_str(m, "year", ""); cJSON_AddNumberToObject(o, "year", atoi(y));
    cJSON_ArrayForEach(d, js_arr(m, "director")) if (cJSON_IsString(d)) { size_t l = strlen(dir); if (l + strlen(d->valuestring) + 2 < sizeof dir) snprintf(dir + l, sizeof dir - l, "%s%s", l ? "," : "", d->valuestring); }
    cJSON_AddStringToObject(o, "dir", dir); memo_put(amMeta, r->imdb, o); }
  net_json_free(a); am_list(r); }
static void am_list(AmReq *r) {
  const cJSON *m = memo_get(amMeta, r->imdb, 1e9); char u[200], k[82], f[8]; r->listed = 1; if (r->gen != r->j->amGen) { am_done(r, AM_NONE); return; }
  if (!m) { if (r->meta >= 2) { r->j->amSoft = 1; am_done(r, AM_NONE); return; } snprintf(u, sizeof u, "https://v3-cinemeta.strem.io/meta/%s/%s.json", r->meta++ ? "series" : "movie", r->imdb); net_get_hdr(u, "User-Agent: " WEB_UA "\nAccept: */*", on_am_meta, r); return; }
  trl_key(js_str(m, "name", ""), k, sizeof k); if (!*k || !(int)js_num(m, "year", 0)) { am_done(r, AM_NONE); return; } /* (a name in another script, or no year to tell it by) */
  trl_list_file(k, f); snprintf(u, sizeof u, AM_LIST "%s.txt", f); am_get(r, u, 5000, on_am_list); }
static void am_page(AmReq *r) { /* the title's page id known (or that it has none) */
  const cJSON *c = memo_get(amIds, r->imdb, 1e9), *known; const char *id = js_str(c, "id", ""); char key[48], u[200]; am_key(r, key, sizeof key);
  if ((known = memo_get(amUrls, key, 6 * 3600))) { if (*known->valuestring) am_get(r, known->valuestring, 5000, on_am_master); else am_done(r, AM_NONE); return; }
  if (!*id) { am_list(r); return; }
  snprintf(u, sizeof u, "https://tv.apple.com/%s/%s/%s", r->store, js_bool(c, "show", 0) ? "show" : "movie", id); am_get(r, u, 7000, on_am_page); }
static void am_id_put(AmReq *r, const char *id) { cJSON *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "id", id); cJSON_AddBoolToObject(o, "show", r->show); memo_put(amIds, r->imdb, o); }
static void on_am_id(int st, const unsigned char *body, size_t len, void *ud) {
  AmReq *r = ud; (void)len;
  if (st < 200 || st >= 300) { if (!r->tries++ && r->gen == r->j->amGen && r->j->amBy - now_s() > 7) { r->j->amAgain = r; r->j->amAgainAt = now_s() + 1.2; } /* (once more, in a moment) */ else { r->j->amSoft = 1; am_list(r); } return; }
  for (r->show = 0; r->show < 2; r->show++) if (trl_list_find((const char *)body, r->imdb, r->show, r->store, r->cand, 1) && am_id_ok(r->cand[0])) { am_id_put(r, r->cand[0]); am_page(r); return; }
  am_list(r); } /* (not under its id, or not in that country) */
static void am_item(AmReq *r) { char f[8], u[200]; trl_list_file(r->imdb, f); snprintf(u, sizeof u, AM_LIST "%s.txt", f); am_get(r, u, 5000, on_am_id); }
/* asked for the language looked for now, unless that country's page is no use */
static void am_ask(Job *j) {
  const TrlLang *l = trl_lang(j->want[j->wi]); double t = now_s(); if (!j->amBy) j->amBy = t + AM_SECS;
  if (!l || !l->store[0] || !valid_tt(j->imdb, 5, 10) || t >= j->amBy) { j->amSt = AM_NONE; return; }
  j->amSt = AM_ASK; AmReq *r = calloc(1, sizeof *r); r->j = j; j->refs++; r->gen = ++j->amGen; cpy(r->imdb, sizeof r->imdb, j->imdb); cpy(r->store, sizeof r->store, l->store); cpy(r->lang, sizeof r->lang, l->tag);
  { char key[48]; am_key(r, key, sizeof key); if (memo_get(amIds, r->imdb, 1e9) || memo_get(amUrls, key, 6 * 3600)) { am_page(r); return; } }
  am_item(r); }
/* IMDb's best trailer in that language (its own region's before another's) */
static const cJSON *imdb_in(const Job *j, const char *want) { const cJSON *v, *b = NULL; int best = 0; cJSON_ArrayForEach(v, j->imdbList) { int m = js_bool(v, "trailer", 0) ? trl_match(js_str(v, "lang", ""), want) : 0; if (m > best) { best = m; b = v; } } return b; }
static void own_reply(Job *j, cJSON *o, const char *lang) {
  cJSON_AddStringToObject(o, "own", j->own); cJSON_DeleteItemFromObjectCaseSensitive(o, "name"); cJSON_DeleteItemFromObjectCaseSensitive(o, "runtime"); cJSON_DeleteItemFromObjectCaseSensitive(o, "source"); cJSON_DeleteItemFromObjectCaseSensitive(o, "lang");
  cJSON_AddStringToObject(o, "name", "Trailer"); cJSON_AddStringToObject(o, "source", "apple"); cJSON_AddStringToObject(o, "lang", lang); j->wi = j->nwant + 1; reply(j, o); }
/* one language alone: its page first (often the same cut as the one playing, so the place can be kept), then IMDb's in it */
static void only_step(Job *j) {
  if (j->amSt == AM_ASK || j->wi) return;
  if (j->amSt == AM_FOUND && j->own) { own_reply(j, cJSON_CreateObject(), j->want[0]); return; }
  const cJSON *v = imdb_in(j, j->want[0]); j->wi = j->nwant + 1; if (v) imdb_reply(j, v, js_arr(v, "subs")); else reply(j, err_obj("unavailable")); }
static void lang_step(Job *j) {
  if (j->sent || (j->got < 2 && !(j->only && j->amSt == AM_FOUND)) || j->wi > j->nwant) return;
  if (j->only) { only_step(j); return; }
  for (; j->wi < j->nwant; j->wi++, j->amSt = AM_IDLE) {
    const char *w = j->want[j->wi]; if (!strcmp(w, TRL_ORIG)) break;
    const cJSON *v = imdb_in(j, w), *v0 = cJSON_GetArrayItem(j->imdbList, 0);
    if (v) { j->amGen++; if (v == v0) break; /* (the one picked anyway, with the captions it finds) */ j->wi = j->nwant + 1; imdb_reply(j, v, js_arr(v, "subs")); return; }
    if (j->amSt == AM_IDLE) { int at = j->wi; am_ask(j); if (j->wi != at || j->sent) return; } /* (answered at once, from what is kept: this went on from there) */
    if (j->amSt == AM_ASK) return;
    if (j->amSt == AM_FOUND && j->own) { cJSON *o = v0 ? imdb_obj(j, v0, NULL) : cJSON_CreateObject(); /* (IMDb's kept beside it, should it fail) */
      own_reply(j, o, w); return; } }
  j->wi = j->nwant + 1; decide_any(j);
}
static void decide(Job *j) { lang_step(j); }
static void with_yt(Job *j) {
  j->got = 0;
  if (j->nyt && !j->lq) yt_captioned(j); else { j->caps = cJSON_CreateArray(); j->capsFired = 1; j->got++; } /* no captions to match: no timer either */
  if (j->nwant && !j->amSt && trl_lang(j->want[0]) && (j->only || strcmp(j->want[0], "en"))) am_ask(j); /* (beside IMDb, which has the English ones) */
  imdb_trailers(j);
}

/* ---- every YouTube trailer Cinemeta knows for a title (movie, then series) ------------------------- */
static int add_ids(Job *j, const cJSON *arr) {
  const cJSON *t; cJSON_ArrayForEach(t, arr) { if (j->nyt >= 5) break; const char *s = js_str(t, "source", ""); if (!*s) s = js_str(t, "ytId", "");
    if (!*s || !valid_yt(s)) continue; int dup = 0; for (int i = 0; i < j->nyt; i++) if (!strcmp(j->yt[i], s)) dup = 1;
    if (!dup) cpy(j->yt[j->nyt++], sizeof j->yt[0], s); }
  return j->nyt;
}
static void cine_next(Job *j);
static void on_cine(int st, const unsigned char *body, size_t len, void *ud) {
  Job *j = ud; cJSON *r = st > 0 ? net_json(body) : NULL; const cJSON *m = js_obj(r, "meta");
  j->nyt = 0; add_ids(j, js_arr(m, "trailers")); add_ids(j, js_arr(m, "trailerStreams"));
  cJSON_Delete(r);
  if (j->nyt) { cJSON *ids = cJSON_CreateArray(); for (int i = 0; i < j->nyt; i++) cJSON_AddItemToArray(ids, cJSON_CreateString(j->yt[i])); memo_put(cineYt, j->imdb, ids); with_yt(j); }
  else cine_next(j);
  job_unref(j);
}
static void cine_next(Job *j) {
  static const char *types[] = { "movie", "series" };
  if (j->cineTi >= 2) { with_yt(j); return; }
  char u[256]; snprintf(u, sizeof u, "https://v3-cinemeta.strem.io/meta/%s/%s.json", types[j->cineTi++], j->imdb);
  j->refs++; net_get_hdr(u, "User-Agent: " WEB_UA "\nAccept: */*", on_cine, j);
}
static void cinemeta_yt(Job *j) {
  if (!valid_tt(j->imdb, 1, 20)) { with_yt(j); return; }
  const cJSON *c = memo_get(cineYt, j->imdb, 1e12), *s;
  if (c) { j->nyt = 0; cJSON_ArrayForEach(s, c) if (cJSON_IsString(s) && j->nyt < 8) cpy(j->yt[j->nyt++], sizeof j->yt[0], s->valuestring); with_yt(j); return; }
  cine_next(j);
}

/* ---- the API ----------------------------------------------------------------------------------------- */
unsigned trailer_find(const char *imdbId, const char *ytIds, int lowQuality, TrailerCb cb, void *ud) {
  Job *j = calloc(1, sizeof *j); j->tok = nextTok++; j->lq = !!lowQuality; j->cb = cb; j->ud = ud; j->refs = 1; j->next = jobs; jobs = j;
  cpy(j->imdb, sizeof j->imdb, imdbId);
  if (j->imdb[0]) j->nwant = trl_choices(i18n_lang(), store_get("trailerLang1", "auto"), store_get("trailerLang2", "eng"), store_get("trailerLang3", TRL_ORIG), j->want);
  { char lk[TRL_MAX * 8 + 4] = ""; for (int i = 0; i < j->nwant; i++) { size_t l = strlen(lk); snprintf(lk + l, sizeof lk - l, "%s%s", i ? "," : "", j->want[i]); } snprintf(j->key, sizeof j->key, "%s|%s|%d|%s", j->imdb, lk, j->lq, ytIds ? ytIds : ""); }
  j->deadline = now_s() + 20; /* the TV can be busy (app start): slow beats failed, but never a hang on a dead upstream */
  const cJSON *tc = memo_get(trCache, j->key, 1800);
  if (tc) { j->sent = 1; j->out = cJSON_Duplicate(tc, 1); j->deliver = 1; j->refs++; }
  else {
    char buf[200]; cpy(buf, sizeof buf, ytIds);
    for (char *s = strtok(buf, ","); s && j->nyt < 8; s = strtok(NULL, ",")) if (valid_yt(s)) cpy(j->yt[j->nyt++], sizeof j->yt[0], s);
    if (j->nyt || !j->imdb[0]) with_yt(j); else cinemeta_yt(j);
  }
  unsigned tok = j->tok; job_unref(j); /* the start's own ref */
  return tok;
}
unsigned trailer_find_lang(const char *imdbId, const char *tag, TrailerCb cb, void *ud) {
  Job *j = calloc(1, sizeof *j); j->tok = nextTok++; j->only = 1; j->cb = cb; j->ud = ud; j->refs = 1; j->next = jobs; jobs = j;
  cpy(j->imdb, sizeof j->imdb, imdbId); cpy(j->want[0], sizeof j->want[0], tag); j->nwant = 1; snprintf(j->key, sizeof j->key, "%s|=%s", j->imdb, tag); j->deadline = now_s() + 20;
  const cJSON *tc = memo_get(trCache, j->key, 1800); if (tc) { j->sent = 1; j->out = cJSON_Duplicate(tc, 1); j->deliver = 1; j->refs++; } else with_yt(j); /* (no YouTube ids: which language one is in is not known) */
  unsigned tok = j->tok; job_unref(j); return tok; }
typedef struct { char imdb[24]; void (*cb)(const char *, void *); void *ud; } OrigReq;
static void on_orig(int st, const unsigned char *body, size_t len, void *ud) { OrigReq *r = ud; char t[8] = ""; (void)len;
  if (st >= 200 && st < 300) trl_list_orig((const char *)body, r->imdb, t); fprintf(stderr, "[trailer] %s was made in \"%s\"\n", r->imdb, t); r->cb(t, r->ud); free(r); }
void trailer_orig_lang(const char *imdbId, void (*cb)(const char *, void *), void *ud) {
  OrigReq *r = calloc(1, sizeof *r); char f[8], u[200]; cpy(r->imdb, sizeof r->imdb, imdbId); r->cb = cb; r->ud = ud; trl_list_file(r->imdb, f); snprintf(u, sizeof u, AM_LIST "%s.txt", f); net_get_timeout(u, 5000, on_orig, r); }
unsigned trailer_find_meta(const cJSON *meta, const char *id, int lowQuality, TrailerCb cb, void *ud) {
  /* an addon's trailer given as a plain video address (a stream with a url, not a YouTube id): played as it is */
  { const cJSON *ts = js_arr(meta, "trailerStreams"), *t; if (ts) cJSON_ArrayForEach(t, ts) { const char *u = js_str(t, "url", "");
      if (strncmp(u, "http://", 7) && strncmp(u, "https://", 8)) continue;
      Job *j = calloc(1, sizeof *j); j->tok = nextTok++; j->cb = cb; j->ud = ud; j->sent = 1; j->deliver = 1; j->refs = 1; j->next = jobs; jobs = j;
      cJSON *o = cJSON_CreateObject(); int hls = strstr(u, ".m3u8") != NULL;
      cJSON_AddStringToObject(o, hls ? "hls" : "url", u); if (hls) cJSON_AddStringToObject(o, "url", u);
      cJSON_AddStringToObject(o, "name", js_str(t, "title", js_str(t, "name", "Trailer"))); cJSON_AddStringToObject(o, "source", "addon");
      j->out = o; fprintf(stderr, "[trailer] %s -> the addon's own address\n", id ? id : ""); return j->tok; } }
  char imdb[24], yt[128]; trailer_imdb_id(meta, id, imdb, sizeof imdb); trailer_yt_ids(meta, yt, sizeof yt);
  if (!imdb[0] && !yt[0]) { /* nothing to look up: the answer still comes on a tick */
    Job *j = calloc(1, sizeof *j); j->tok = nextTok++; j->cb = cb; j->ud = ud; j->sent = 1; j->out = err_obj("unavailable"); j->deliver = 1; j->refs = 1; j->next = jobs; jobs = j;
    return j->tok; }
  return trailer_find(imdb, yt, lowQuality, cb, ud);
}
void trailer_cancel(unsigned tok) { for (Job *j = jobs; j; j = j->next) if (j->tok == tok) j->cancelled = 1; }
void trailer_tick(void) {
  if (!jobs) return;
  double t = now_s();
  for (Job *j = jobs, *n; j; j = n) {
    j->refs++; /* nothing below may free it while it is looked at */
    if (j->deliver) { deliver(j); j->refs--; }  /* the ref send() took */
    if (!j->sent && t >= j->deadline) { send(j, err_obj("timeout")); deliver(j); j->refs--; }
    if (j->imdbRetryAt && t >= j->imdbRetryAt) { j->imdbRetryAt = 0; imdb_ask(j); }
    if (j->caps && !j->capsFired && t >= j->capsCapAt) caps_fin(j);
    if (j->amAgain && t >= j->amAgainAt) { AmReq *r = j->amAgain; j->amAgain = NULL; if (r->gen == j->amGen) am_item(r); else am_done(r, AM_NONE); }
    if (j->amSt == AM_ASK && t >= j->amBy) { j->amGen++; j->amSt = AM_NONE; j->amSoft = 1; fprintf(stderr, "[trailer] %s: its page took too long\n", j->imdb); lang_step(j); }
    n = j->next; job_unref(j);
  }
}

/* ---- what a title offers ------------------------------------------------------------------------------ */
const char *trailer_imdb_id(const cJSON *meta, const char *id, char *out, size_t cap) {
  const char *x = js_str(meta, "imdb_id", ""); if (!*x) x = id ? id : ""; if (!*x) x = js_str(meta, "id", "");
  char b[64]; cpy(b, sizeof b, x); char *c = strchr(b, ':'); if (c) *c = 0;
  cpy(out, cap, valid_tt(b, 1, 20) ? b : ""); return out;
}
const char *trailer_yt_ids(const cJSON *meta, char *out, size_t cap) {
  Job tmp; memset(&tmp, 0, sizeof tmp); add_ids(&tmp, js_arr(meta, "trailers")); add_ids(&tmp, js_arr(meta, "trailerStreams"));
  out[0] = 0; for (int i = 0; i < tmp.nyt; i++) { size_t l = strlen(out); snprintf(out + l, cap - l, "%s%s", i ? "," : "", tmp.yt[i]); }
  return out;
}
int trailer_available(const cJSON *meta, const char *id) {
  char b[24];
  return cJSON_GetArraySize(js_arr(meta, "trailers")) > 0 || cJSON_GetArraySize(js_arr(meta, "trailerStreams")) > 0 || *trailer_imdb_id(meta, id, b, sizeof b);
}

/* ---- captions ------------------------------------------------------------------------------------------ */
typedef struct { void (*cb)(Cue *, int, void *); void *ud; } SubReq;
static void on_sub(int st, const unsigned char *body, size_t len, void *ud) {
  SubReq *r = ud; Cue *c = NULL; int n = 0;
  if (st >= 200 && st < 300 && len) n = subs_parse_any((const char *)body, &c);
  if (st < 0) { free(r); return; }
  r->cb(c, n, r->ud); free(r);
}
unsigned trailer_sub_load(const TrailerSub *s, void (*cb)(Cue *, int, void *), void *ud) {
  SubReq *r = malloc(sizeof *r); r->cb = cb; r->ud = ud;
  return net_get_hdr(s->url, is_yt_host(s->url) ? "User-Agent: " YT_UA "\nAccept: */*" : "User-Agent: " WEB_UA "\nAccept: */*", on_sub, r);
}
