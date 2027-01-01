#include "core/trlang.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

static const TrlLang L[] = {
  { "eng", "en", "us" }, { "ita", "it", "it" }, { "fre", "fr", "fr" }, { "spa", "es", "es" }, { "spl", "es-419", "mx" }, { "ger", "de", "de" }, { "por", "pt", "pt" }, { "pob", "pt-BR", "br" },
  { "ara", "ar", "ae" }, { "rus", "ru", "" }, { "tur", "tr", "tr" }, { "pol", "pl", "pl" }, { "dut", "nl", "nl" }, { "gre", "el", "gr" }, { "rum", "ro", "ro" }, { "swe", "sv", "se" },
  { "heb", "he", "il" }, { "hin", "hi", "in" }, { "jpn", "ja", "jp" }, { "kor", "ko", "kr" }, { "chi", "zh", "tw" }, { "zht", "zh-Hant", "tw" }, { "dan", "da", "dk" }, { "fin", "fi", "fi" },
  { "nor", "no", "no" }, { "hun", "hu", "hu" }, { "cze", "cs", "cz" }, { "slo", "sk", "sk" }, { "bul", "bg", "bg" }, { "ukr", "uk", "ua" }, { "hrv", "hr", "hr" }, { "srp", "sr", "" },
  { "ind", "id", "id" }, { "vie", "vi", "vn" }, { "per", "fa", "" } };
const TrlLang *trl_lang(const char *s) { for (size_t i = 0; s && i < sizeof L / sizeof *L; i++) if (!strcasecmp(L[i].code, s) || !strcasecmp(L[i].tag, s)) return &L[i]; return NULL; }

int trl_choices(const char *ui, const char *a, const char *b, const char *c, char out[TRL_MAX][8]) {
  const char *in[TRL_MAX] = { a, b, c }; int n = 0;
  for (int i = 0; i < TRL_MAX; i++) {
    const char *v = in[i]; if (!v || !*v || !strcmp(v, "none")) continue;
    if (!strcmp(v, "auto")) { if (!ui || !strncmp(ui, "en", 2)) v = TRL_ORIG; else v = ui; }
    if (strcmp(v, TRL_ORIG)) { const TrlLang *l = trl_lang(v); if (!l) continue; v = l->tag; }
    int dup = 0; for (int k = 0; k < n; k++) dup |= !strcmp(out[k], v); if (dup) continue;
    snprintf(out[n++], 8, "%s", v);
    if (!strcmp(v, TRL_ORIG)) break; /* (there is always one: nothing after it is reached) */
  }
  return n == 1 && !strcmp(out[0], TRL_ORIG) ? 0 : n;
}

static size_t prim(const char *t) { return strcspn(t, "-_"); }
int trl_match(const char *tag, const char *want) {
  if (!tag || !*tag || !want || !*want) return 0;
  size_t a = prim(tag), b = prim(want); int same = a == b && !strncasecmp(tag, want, a);
  if (!same) { /* one language under two codes */
    static const char *const AL[][2] = { { "nb", "no" }, { "nn", "no" }, { "cmn", "zh" }, { "yue", "zh" }, { "iw", "he" }, { "in", "id" } };
    for (size_t i = 0; i < sizeof AL / sizeof *AL; i++) if (strlen(AL[i][0]) == a && !strncasecmp(tag, AL[i][0], a) && strlen(AL[i][1]) == b && !strncasecmp(want, AL[i][1], b)) return 2;
    return 0; }
  const char *r = tag[a] ? tag + a + 1 : "";
  if (!strcasecmp(want, "es")) return !*r || !strcasecmp(r, "ES") ? 2 : 1;
  if (!strcasecmp(want, "es-419")) return *r && strcasecmp(r, "ES") ? 2 : 1;
  if (!strcasecmp(want, "pt")) return !*r || !strcasecmp(r, "PT") ? 2 : 1;
  if (!strcasecmp(want, "pt-BR")) return !strcasecmp(r, "BR") ? 2 : 1;
  return 2;
}
const char *trl_tag(const char *t) { const char *b = ""; int best = 0; for (size_t i = 0; t && i < sizeof L / sizeof *L; i++) { int m = trl_match(t, L[i].tag); if (m > best) { best = m; b = L[i].tag; } } return b; }
int trl_alts(char want[][8], int nwant, const char *orig, char out[TRL_ALT][8]) {
  int n = 0; for (int i = 0; i < nwant + 2; i++) { const char *v = trl_tag(i < nwant ? want[i] : i == nwant ? orig : "en"); if (i < nwant && !strcmp(want[i], TRL_ORIG)) continue;
    int dup = !*v || n >= TRL_ALT; for (int k = 0; k < n; k++) dup |= !strcmp(out[k], v); if (!dup) snprintf(out[n++], 8, "%s", v); }
  return n; }

/* ---- the page ---- */
int trl_page_trailer(const char *html, char *out, size_t cap) {
  out[0] = 0; const char *sh = html ? strstr(html, "\"id\":\"uts.col.Trailers.") : NULL; if (!sh) return 0;
  static const char K[] = "\"hlsUrl\":\"", S[] = "\"id\":\"uts.col."; const char *p = strstr(sh, K); if (!p) return 0;
  for (const char *q = sh; (q = strstr(q, S)) && q < p; q += sizeof S - 1) if (strncmp(q + sizeof S - 1, "Trailers.", 9)) return 0; /* (another shelf began before it: an extra's, not a trailer) */
  p += sizeof K - 1;
  size_t o = 0; for (; *p && *p != '"'; p++) { char c = *p;
    if (c == '\\') { if (p[1] == '/') { c = '/'; p++; } else if (!strncmp(p, "\\u0026", 6)) { c = '&'; p += 5; } else break; }
    if (o + 1 >= cap) { out[0] = 0; return 0; } out[o++] = c; }
  out[o] = 0;
  const char *h = out + 8; size_t hl = strncmp(out, "https://", 8) ? 0 : strcspn(h, "/"); static const char D[] = ".itunes.apple.com";
  if (*p != '"' || hl < sizeof D || strncasecmp(h + hl - (sizeof D - 1), D, sizeof D - 1)) { out[0] = 0; return 0; }
  return 1;
}

/* ---- the list of pages ---- */
/* what U+00C0..U+017F are without their marks, two letters each (tools/trailer-pages/build.mjs does the same) */
static const char FOLD[] =
  "a a a a a a aec e e e e i i i i d n o o o o o   o u u u u y thss"
  "a a a a a a aec e e e e i i i i d n o o o o o   o u u u u y thy "
  "a a a a a a c c c c c c c c d d d d e e e e e e e e e e g g g g "
  "g g g g h h h h i i i i i i i i i i     j j k k   l l l l l l   "
  "  l l n n n n n n       o o o o o o oeoer r r r r r s s s s s s "
  "s s t t t t     u u u u u u u u u u u u w w y y y z z z z z z   ";
void trl_key(const char *s, char *out, size_t cap) {
  size_t o = 0, w = 0; if (cap > 81) cap = 81; /* w: where this word began */
  for (const unsigned char *p = (const unsigned char *)(s ? s : ""); ; p++) {
    unsigned c = *p; char a[3] = "";
    if (c == '\\' && p[1] == 'u') { char h[5] = ""; size_t n = 0; while (n < 4 && p[2 + n]) { h[n] = (char)p[2 + n]; n++; } if (n == 4) { c = (unsigned)strtoul(h, NULL, 16); p += 5; } } /* (a page's JSON) */
    else if (c >= 0xC0) { int n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1; c &= 0x3Fu >> n; while (n-- && (p[1] & 0xC0) == 0x80) c = c << 6 | (*++p & 0x3F); }
    if (c >= 'A' && c <= 'Z') c += 32;
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) a[0] = (char)c;
    else if (c >= 0xC0 && c < 0x180) { memcpy(a, FOLD + (c - 0xC0) * 2, 2); if (a[1] == ' ') a[1] = 0; if (a[0] == ' ') a[0] = 0; }
    else if (c >= 0x80 || c == '\'') continue; /* (another script, an apostrophe: nothing, and no new word) */
    if (!a[0] && c < 0x80) { if (o - w == 3 && !memcmp(out + w, "and", 3)) o = w; w = o; if (!c) break; continue; }
    for (int i = 0; a[i] && o + 1 < cap; i++) out[o++] = a[i]; }
  out[o] = 0; }
void trl_list_file(const char *key, char out[8]) { unsigned h = 0x811c9dc5u; for (const unsigned char *p = (const unsigned char *)key; *p; p++) h = (h ^ *p) * 0x01000193u; snprintf(out, 8, "%03x", h & 1023); }
int trl_list_find(const char *list, const char *key, int show, const char *store, char out[][64], int max) {
  size_t kl = strlen(key); int n = 0; if (!kl || strlen(store) != 2) return 0;
  for (const char *p = list ? list : ""; *p && n < max; ) { const char *e = p + strcspn(p, "\r\n");
    if (!strncmp(p, key, kl) && p[kl] == ' ' && p[kl + 1] == (show ? 's' : 'm') && p[kl + 2] == ' ') { const char *id = p + kl + 3; size_t il = strcspn(id, " \r\n");
      if (il && il <= 40 && id[il] == ' ') for (const char *c = id + il + 1; c + 2 <= e; c += 2) if (!strncmp(c, store, 2)) { snprintf(out[n++], 64, "umc.cmc.%.*s", (int)il, id); break; } }
    p = e + strspn(e, "\r\n"); }
  return n; }
int trl_list_orig(const char *list, const char *imdb, char out[8]) {
  size_t kl = strlen(imdb); out[0] = 0;
  for (const char *p = kl && list ? list : ""; *p; ) { const char *e = p + strcspn(p, "\r\n");
    if (!strncmp(p, imdb, kl) && !strncmp(p + kl, " o ", 3)) { char t[8]; snprintf(t, sizeof t, "%.*s", (int)(e - p - kl - 3), p + kl + 3); snprintf(out, 8, "%s", trl_tag(t)); return out[0] != 0; }
    p = e + strspn(e, "\r\n"); }
  return 0; }
/* one of the names in a page's "director" list (or in ours, by commas) */
static int same_people(const char *p, const char *end, const char *want) {
  static const char K[] = "\"name\""; char a[82], b[82], nm[256];
  for (; (p = strstr(p, K)) && p < end; ) { p += sizeof K - 1; p += strspn(p, " \t\r\n:"); if (*p != '"') continue; const char *q = ++p; while (*q && *q != '"') q += *q == '\\' && q[1] ? 2 : 1;
    snprintf(nm, sizeof nm, "%.*s", (int)(q - p), p); trl_key(nm, a, sizeof a); p = q;
    for (const char *w = want; *w; ) { size_t l = strcspn(w, ","); snprintf(nm, sizeof nm, "%.*s", (int)l, w); trl_key(nm, b, sizeof b); if (*a && !strcmp(a, b)) return 1; w += l; w += *w == ','; } }
  return 0; }
int trl_page_is(const char *html, int year, const char *directors) {
  static const char D[] = "\"datePublished\"", R[] = "\"director\""; const char *p = html ? strstr(html, D) : NULL; if (!p || !year) return 0;
  p += sizeof D - 1; p += strspn(p, " \t\r\n:\""); int y = atoi(p), off = y > year ? y - year : year - y; if (y < 1870 || off > 2) return 0;
  const char *d = directors && *directors ? strstr(html, R) : NULL, *e = d ? strpbrk(d, "[]") : NULL; if (e && *e == '[') e = strchr(e, ']');
  if (d && e && e - d < 4000 && strstr(d, "\"name\"") && strstr(d, "\"name\"") < e) return same_people(d, e, directors); /* (a film's: they settle it) */
  return off <= 1; }

/* ---- the playlist ---- */
/* one attribute of a tag's list (NAME=value or NAME="value"), commas inside quotes left alone; 0 when it isn't there */
static int attr(const char *p, const char *end, const char *name, char *out, size_t cap) {
  size_t nl = strlen(name); out[0] = 0; while (p < end && *p != ':') p++; if (p < end) p++;
  while (p < end) {
    const char *k = p; while (p < end && *p != '=') p++; if (p >= end) return 0;
    size_t kl = (size_t)(p - k); const char *v = ++p, *ve;
    if (p < end && *p == '"') { v = ++p; while (p < end && *p != '"') p++; ve = p; if (p < end) p++; while (p < end && *p != ',') p++; } else { while (p < end && *p != ',') p++; ve = p; }
    if (p < end) p++;
    if (kl == nl && !strncmp(k, name, nl)) { size_t l = (size_t)(ve - v); if (l >= cap) return 0; memcpy(out, v, l); out[l] = 0; return 1; } }
  return 0;
}
static const char *line_end(const char *p) { return p + strcspn(p, "\r\n"); }
static const char *line_next(const char *p) { p = line_end(p); return p + strspn(p, "\r\n"); }
/* the sound list of that group in that language: how well it matches (0 none), its address */
static int sound_of(const char *master, const char *group, const char *want, char *uri, size_t cap) {
  int best = 0; char t[2048];
  for (const char *p = master; *p; p = line_next(p)) { if (strncmp(p, "#EXT-X-MEDIA:", 13)) continue; const char *e = line_end(p);
    if (!attr(p, e, "TYPE", t, sizeof t) || strcmp(t, "AUDIO") || !attr(p, e, "GROUP-ID", t, sizeof t) || strcmp(t, group)) continue;
    if (attr(p, e, "CHARACTERISTICS", t, sizeof t) && strstr(t, "describes-video")) continue; /* (the picture described: another track in the same language) */
    if (!attr(p, e, "LANGUAGE", t, sizeof t)) continue; int m = trl_match(t, want); if (m <= best) continue;
    if (!attr(p, e, "URI", t, sizeof t) || strncmp(t, "https://", 8) || strlen(t) >= cap) continue;
    best = m; snprintf(uri, cap, "%s", t); }
  return best;
}
int trl_playlist(const char *m, const char *want, int maxW, double maxBps, char *out, size_t cap) {
  out[0] = 0; if (!m || strncmp(m, "#EXTM3U", 7)) return 0;
  for (const char *p = m; *p; p = line_next(p)) if (!strncmp(p, "#EXT-X-KEY", 10) || !strncmp(p, "#EXT-X-SESSION-KEY", 18)) return -1;
  double best = 0; char codecs[128], range[16], res[32], group[256], bw[32], snd[2048]; int w, h;
  for (const char *p = m; *p; p = line_next(p)) { if (strncmp(p, "#EXT-X-STREAM-INF:", 18)) continue; const char *e = line_end(p), *u = line_next(p), *ue;
    while (*u == '#') u = line_next(u); ue = line_end(u); if (strncmp(u, "https://", 8)) continue;
    if (!attr(p, e, "CODECS", codecs, sizeof codecs) || !strstr(codecs, "avc1") || !strstr(codecs, "mp4a")) continue; /* (H.264 and AAC: every TV plays them) */
    if (attr(p, e, "VIDEO-RANGE", range, sizeof range) && strcmp(range, "SDR")) continue;
    w = h = 0; if (!attr(p, e, "RESOLUTION", res, sizeof res) || sscanf(res, "%dx%d", &w, &h) != 2 || w <= 0 || w > maxW) continue;
    if (!attr(p, e, "AUDIO", group, sizeof group)) continue; int lm = sound_of(m, group, want, snd, sizeof snd); if (!lm) continue;
    if (!attr(p, e, "AVERAGE-BANDWIDTH", bw, sizeof bw) && !attr(p, e, "BANDWIDTH", bw, sizeof bw)) continue; double b = atof(bw);
    int light = b <= maxBps; double s = lm * 1e10 + (light ? 1e9 : 0) + (strstr(codecs, "mp4a.40.2") && !strstr(codecs, "mp4a.40.29") ? 1e8 : 0) + w * 1e4 + (light ? b : -b) / 1e4;
    if (s <= best) continue;
    char peak[32]; if (!attr(p, e, "BANDWIDTH", peak, sizeof peak)) snprintf(peak, sizeof peak, "%s", bw);
    int n = snprintf(out, cap, "#EXTM3U\n#EXT-X-VERSION:7\n#EXT-X-INDEPENDENT-SEGMENTS\n"
      "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"a\",NAME=\"%s\",LANGUAGE=\"%s\",DEFAULT=YES,AUTOSELECT=YES,CHANNELS=\"2\",URI=\"%s\"\n"
      "#EXT-X-STREAM-INF:BANDWIDTH=%s,CODECS=\"%s\",RESOLUTION=%dx%d,AUDIO=\"a\"\n%.*s\n", want, want, snd, peak, codecs, w, h, (int)(ue - u), u);
    if (n < 0 || (size_t)n >= cap) { out[0] = 0; return 0; } best = s; }
  return best > 0;
}
