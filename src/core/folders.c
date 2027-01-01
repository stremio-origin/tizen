#include "core/folders.h"
#include "core/addons.h"
#include "core/i18n.h"
#include "core/json.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

/* the streaming services: the code the catalog addons know them by ("streaming.nfx"), and the names a catalog may carry
   (of two in one title the longer: Netflix Kids, not Netflix) */
typedef struct { const char *code, *name, *alias; uint32_t tint; } Plat;
static const Plat PLAT[] = {
  { "nfx", "Netflix", NULL, 0xffb00610u }, { "amp", "Prime Video", "Amazon Prime", 0xff0b6fb8u }, { "dnp", "Disney+", "Disney Plus", 0xff123a9cu },
  { "atp", "Apple TV+", "Apple TV", 0xff3a3a40u }, { "hbm", "HBO Max", "HBO", 0xff4a1fb0u }, { "pmp", "Paramount+", "Paramount Plus", 0xff0a4fd0u }, { "sky", "Sky Go", NULL, 0xff15489eu },
  { "nfk", "Netflix Kids", NULL, 0xffb0122au }, { "sst", "SkyShowtime", NULL, 0xff5a1f9eu }, { "cru", "Crunchyroll", NULL, 0xffc65a10u }, { "dpe", "Discovery+", "Discovery Plus", 0xff1a4a9au }, { "hlu", "Hulu", NULL, 0xff128a52u },
  { "pcp", "Peacock", NULL, 0xff6a5a10u }, { "cpd", "Canal+", "Canal Plus", 0xff33333au }, { "mub", "MUBI", NULL, 0xff1d3a8au }, { NULL, "RaiPlay", "Rai Play", 0xff12509au },
  { NULL, "Mediaset Infinity", NULL, 0xff2a3f9eu }, { NULL, "TIMVISION", "TIM Vision", 0xff12409au }, { "crv", "Crave", NULL, 0xff1a5fa0u }, { "sta", "Starz", NULL, 0xff2a2a30u },
  { "bet", "BET+", NULL, 0xff7a1f6au }, { "crc", "Criterion Channel", NULL, 0xff4a4038u }, { "hid", "HIDIVE", NULL, 0xff0f7a96u }, { "cts", "Curiosity Stream", "CuriosityStream", 0xff9a5a12u },
  { "mgl", "MagellanTV", NULL, 0xff1a5a7au }, { "hay", "Hayu", NULL, 0xffa8246au }, { "clv", "Clarovideo", "Claro video", 0xffa81a1au }, { "gop", "Globoplay", NULL, 0xffb03a12u },
  { "hst", "JioHotstar", "Hotstar", 0xff163a8au }, { "slv", "Sony Liv", "SonyLIV", 0xff8a4a10u }, { "zee", "Zee5", NULL, 0xff6a1a9au }, { "nlz", "NLZIET", NULL, 0xff9a4a12u },
  { "vil", "Videoland", NULL, 0xffa81a30u }, { "wow", "WOW", NULL, 0xff5a1a8au }, { "blv", "BluTV", NULL, 0xff1a6aa8u },
};
#define NPLAT ((int)(sizeof PLAT / sizeof *PLAT))
typedef struct { const char *name, *alias[3]; uint32_t tint; } Genre;
static const Genre GENRE[] = {
  { "Action", { "Action & Adventure" }, 0xff9e2a1au }, { "Comedy", { NULL }, 0xff9a6a10u }, { "Horror", { NULL }, 0xff5e0f1au }, { "Sci-Fi", { "Science Fiction", "Sci-Fi & Fantasy" }, 0xff145a8eu },
  { "Thriller", { NULL }, 0xff33404eu }, { "Drama", { NULL }, 0xff6a2f5eu }, { "Animation", { NULL }, 0xff127a6eu }, { "Adventure", { NULL }, 0xff2f6a2au }, { "Crime", { NULL }, 0xff3a3444u },
  { "Fantasy", { NULL }, 0xff5a2f96u }, { "Mystery", { NULL }, 0xff24406eu }, { "Family", { "Kids" }, 0xff1f7a9au }, { "Romance", { NULL }, 0xff9a2a58u }, { "War", { "War & Politics" }, 0xff55502au }, { "Documentary", { NULL }, 0xff2a5f4eu },
};
#define NGENRE ((int)(sizeof GENRE / sizeof *GENRE))
static const uint32_t TINTS[] = { 0xff5a2f96u, 0xff145a8eu, 0xff9a2a58u, 0xff127a6eu, 0xff9a5a12u, 0xff33408eu, 0xff7a1f6au, 0xff2f6a2au };
static uint32_t tint_of(const char *s) { unsigned h = 2166136261u; for (; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u; return TINTS[(h >> 8) % (sizeof TINTS / sizeof *TINTS)]; }

static FoldSec *secs; static int nsec; static unsigned sig; static int made;
#define PUT(dst, src) snprintf(dst, sizeof(dst), "%s", src)

void fold_free(Fold *f) { free(f->src); f->src = NULL; f->n = 0; }
void folds_free(Fold *f, int n) { for (int i = 0; i < n; i++) fold_free(&f[i]); free(f); }
void fold_copy(Fold *to, const Fold *from) { *to = *from; to->src = NULL; if (from->n) { to->src = malloc((size_t)from->n * sizeof *to->src); if (to->src) memcpy(to->src, from->src, (size_t)from->n * sizeof *to->src); else to->n = 0; } }
static void src_add(Fold *f, int ai, int ci, const char *genre, const char *name, const char *type) {
  for (int i = 0; i < f->n; i++) if (f->src[i].ai == ai && f->src[i].ci == ci && !strcmp(f->src[i].genre, genre)) return;
  FoldSrc *g = realloc(f->src, (size_t)(f->n + 1) * sizeof *g); if (!g) return; f->src = g; FoldSrc *s = &g[f->n++]; s->ai = ai; s->ci = ci; PUT(s->genre, genre); PUT(s->name, name); PUT(s->type, type); }
static Fold *fold_add(FoldSec *s, const char *name, uint32_t tint) {
  Fold *g = realloc(s->f, (size_t)(s->n + 1) * sizeof *g); if (!g) return NULL; s->f = g; Fold *f = &g[s->n++]; memset(f, 0, sizeof *f); PUT(f->name, name); f->shape = 1; f->ai = -1; f->tint = tint ? tint : tint_of(name); return f; }
static FoldSec *sec_add(int kind, const char *title) { FoldSec *g = realloc(secs, (size_t)(nsec + 1) * sizeof *g); if (!g) return NULL; secs = g; FoldSec *s = &g[nsec++]; memset(s, 0, sizeof *s); s->kind = kind; s->ai = s->ci = -1; PUT(s->title, title); return s; }

/* needle in s as words of its own ("Max" is not in "Maximum"), whatever the case */
static int has_words(const char *s, const char *needle) {
  size_t l = strlen(needle); for (const char *p = s; *p; p++) if (!strncasecmp(p, needle, l) && (p == s || !isalnum((unsigned char)p[-1])) && !isalnum((unsigned char)p[l])) return 1; return 0; }
static int has_text(const char *s, const char *needle) { size_t l = strlen(needle); for (; *s; s++) if (!strncasecmp(s, needle, l)) return 1; return 0; }
static int plat_of(const char *id, const char *name) {
  if (!strncmp(id, "streaming.", 10)) { size_t l = strcspn(id + 10, "._:-"); for (int i = 0; i < NPLAT; i++) if (PLAT[i].code && strlen(PLAT[i].code) == l && !strncmp(id + 10, PLAT[i].code, l)) return i; }
  int best = -1; size_t len = 0; for (int i = 0; i < NPLAT; i++) for (int k = 0; k < 2; k++) { const char *w = k ? PLAT[i].alias : PLAT[i].name; if (w && strlen(w) > len && has_words(name, w)) { best = i; len = strlen(w); } }
  return best; }
/* a folder called as a service is ("Netflix", not "Netflix and more") */
static const char *plat_called(const char *s) { for (int i = 0; i < NPLAT; i++) if (!strcasecmp(s, PLAT[i].name) || (PLAT[i].alias && !strcasecmp(s, PLAT[i].alias))) return PLAT[i].name; return NULL; }
static int is_anime(const char *id, const char *name, const char *type) {
  return !strncmp(type, "anime", 5) || !strncmp(id, "mal.", 4) || !strncmp(id, "anilist.", 8) || !strncmp(id, "kitsu", 5) || has_text(id, "anime") || has_text(name, "anime"); }
static const char *genre_opt(const cJSON *cat, const Genre *g) { /* the option a catalog offers that genre under, NULL when it does not */
  int req; const cJSON *opts = NULL, *o; if (!addon_cat_extra(cat, "genre", &req, &opts, NULL) || !opts) return NULL;
  const char *want[5] = { g->name, T(g->name), g->alias[0], g->alias[1], g->alias[2] };
  for (int w = 0; w < 5; w++) if (want[w]) cJSON_ArrayForEach(o, opts) if (cJSON_IsString(o) && !strcasecmp(o->valuestring, want[w])) return o->valuestring;
  return NULL; }

typedef struct { int ai, ci, plat, anime; const cJSON *cat; const char *id, *type, *name, *addon; int cine; } Cat;
#define MAXCAT 600
static unsigned mix(unsigned h, const char *s) { for (; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u; return (h ^ 31) * 16777619u; }
static unsigned now_sig(void) {
  unsigned h = 2166136261u ^ i18n_gen(); cJSON *a = sb_addons(); const cJSON *ad, *cat;
  if (a) cJSON_ArrayForEach(ad, a) { const cJSON *m = js_obj(ad, "manifest"); h = mix(h, sb_addon_on(ad) ? "1" : "0"); h = mix(h, js_str(m, "id", "")); h = mix(h, js_str(ad, "transportUrl", ""));
    const cJSON *cs = js_arr(m, "catalogs"); if (cs) cJSON_ArrayForEach(cat, cs) { h = mix(h, js_str(cat, "type", "")); h = mix(h, js_str(cat, "id", "")); h = mix(h, js_str(cat, "name", "")); } }
  return h; }
static void secs_free(void) { for (int i = 0; i < nsec; i++) folds_free(secs[i].f, secs[i].n); free(secs); secs = NULL; nsec = 0; }
static Fold *fold_named(FoldSec *s, const char *name) { for (int i = 0; i < s->n; i++) if (!strcasecmp(s->f[i].name, name)) return &s->f[i]; return NULL; }
static void sec_drop_empty(void) { if (nsec && !secs[nsec - 1].n && secs[nsec - 1].kind != FS_COLL) nsec--; }

static unsigned fgen; unsigned folds_gen(void) { return fgen; }
int folds_refresh(void) {
  unsigned h = now_sig(); if (made && h == sig) return 0; made = 1; sig = h; secs_free(); fgen++;
  Cat *c = calloc(MAXCAT, sizeof *c); if (!c) return 1; int nc = 0, ai = 0, coll = 0; cJSON *a = sb_addons(); const cJSON *ad, *cat;
  if (a) cJSON_ArrayForEach(ad, a) { const cJSON *m = js_obj(ad, "manifest"), *cs = js_arr(m, "catalogs"); int ci = 0, on = sb_addon_on(ad);
    if (on && cs) cJSON_ArrayForEach(cat, cs) { const char *t = js_str(cat, "type", ""), *id = js_str(cat, "id", ""), *nm = js_str(cat, "name", ""); char ex[200];
      if (!strcmp(t, "collection")) { /* (its folders: listed by the catalog, opened by the addon's own answer about each) */
        if (*id && addon_cat_default_extra(cat, ex, sizeof ex) == 0 && addon_serves(ad, "meta", "collection", NULL)) { FoldSec *s = sec_add(FS_COLL, *nm ? nm : js_str(m, "name", "")); if (s) { s->ai = ai; s->ci = ci; coll = 1; } } }
      else if (nc < MAXCAT && sb_disc_cat_ok(cat)) { Cat *k = &c[nc++]; k->ai = ai; k->ci = ci; k->cat = cat; k->id = id; k->type = t; k->name = *nm ? nm : id; k->addon = js_str(m, "name", "");
        k->cine = !strcmp(js_str(m, "id", ""), "com.linvo.cinemeta"); k->plat = plat_of(id, k->name); k->anime = k->plat < 0 && is_anime(id, k->name, t); }
      ci++; }
    ai++; }
  if (!coll) { FoldSec *s = sec_add(FS_PLAT, "Platforms"); /* (in the order above, not the addon's: the known ones first) */
    if (s) for (int p = 0; p < NPLAT; p++) { Fold *f = NULL; for (int i = 0; i < nc; i++) if (c[i].plat == p) { if (!f && (f = fold_add(s, PLAT[p].name, PLAT[p].tint))) f->plat = PLAT[p].name; if (f) src_add(f, c[i].ai, c[i].ci, "", c[i].name, c[i].type); } }
    sec_drop_empty(); s = sec_add(FS_ANIME, "Anime");
    if (s) for (int i = 0; i < nc; i++) if (c[i].anime) { Fold *f = fold_named(s, c[i].name); if (!f && s->n < 24) f = fold_add(s, c[i].name, 0); if (f) src_add(f, c[i].ai, c[i].ci, "", c[i].name, c[i].type); }
    sec_drop_empty(); }
  { FoldSec *s = sec_add(FS_GENRE, "Genres"); /* films and series: Cinemeta's most seen, then up to two lists more of each */
    if (s) for (int g = 0; g < NGENRE; g++) { Fold *f = NULL; int got[2] = { 0, 0 };
      for (int pass = 0; pass < 2; pass++) for (int ty = 0; ty < 2; ty++) for (int i = 0; i < nc && got[ty] < 3; i++) { if (c[i].plat >= 0 || c[i].anime || strcmp(c[i].type, ty ? "series" : "movie")) continue;
        int first = c[i].cine && !strcmp(c[i].id, "top"); if (first == pass || (c[i].cine && !first)) continue; /* (Cinemeta's others are the same titles in another order) */
        const char *o = genre_opt(c[i].cat, &GENRE[g]); if (!o) continue; if (!f) f = fold_add(s, GENRE[g].name, GENRE[g].tint); if (f) src_add(f, c[i].ai, c[i].ci, o, c[i].name, c[i].type); got[ty]++; } }
    sec_drop_empty(); }
  { FoldSec *s = sec_add(FS_ADDON, "Your addons"); /* what is in none of the folders above (with collections: everything, their owner chose what goes in them) */
    if (s) for (int i = 0, was = -1; i < nc; i++) { if (!coll && (c[i].plat >= 0 || c[i].anime)) continue; Fold *f = was == c[i].ai && s->n ? &s->f[s->n - 1] : NULL;
      if (!f) { f = fold_add(s, *c[i].addon ? c[i].addon : "Addon", 0); was = c[i].ai; } if (f && f->n < 60) src_add(f, c[i].ai, c[i].ci, "", c[i].name, c[i].type); }
    sec_drop_empty(); }
  free(c); return 1;
}
FoldSec *folds(int *n) { *n = nsec; return secs; }
void fold_fill(FoldSec *s, const ItemList *l) {
  folds_free(s->f, s->n); s->f = NULL; s->n = 0;
  for (int i = 0; l && i < l->n; i++) { const Item *it = &l->items[i]; if (strcmp(it->type, "collection") || !it->id[0]) continue; Fold *f = fold_add(s, it->name, 0); if (!f) return;
    PUT(f->id, it->id); PUT(f->art, it->poster); PUT(f->bg, it->background); f->shape = it->shape; f->ai = s->ai; f->plat = plat_called(f->name); } }
int fold_meta(const cJSON *meta, int ai, Fold *f, Fold **subs, int *nsubs) {
  *subs = NULL; *nsubs = 0; fold_free(f); const cJSON *col = js_obj(meta, "collection"), *its = js_arr(col, "items"), *ss = js_arr(col, "sources"), *o;
  if (its) { FoldSec s; memset(&s, 0, sizeof s); s.ai = ai; ItemList l = { 0 }; int n = cJSON_GetArraySize(its); l.items = calloc((size_t)(n ? n : 1), sizeof(Item));
    if (l.items) cJSON_ArrayForEach(o, its) { if (l.n < n) sb_fill_item(&l.items[l.n++], o, "collection"); } fold_fill(&s, &l); free(l.items); *subs = s.f; *nsubs = s.n; }
  cJSON *a = sb_addons(); const cJSON *ad = a ? cJSON_GetArrayItem(a, ai) : NULL, *cs = js_arr(js_obj(ad, "manifest"), "catalogs"), *cat;
  if (ss && cs) cJSON_ArrayForEach(o, ss) { const char *t = js_str(o, "type", ""), *id = js_str(o, "catalogId", ""); int ci = 0; /* (each named as in the manifest, exactly) */
    cJSON_ArrayForEach(cat, cs) { if (!strcmp(js_str(cat, "type", ""), t) && !strcmp(js_str(cat, "id", ""), id)) { const char *nm = js_str(o, "name", ""); if (!*nm) nm = js_str(cat, "name", id);
        src_add(f, ai, ci, js_str(o, "genre", ""), nm, t); break; } ci++; } }
  return f->n + *nsubs; }
void fold_row_title(const Fold *f, const FoldSrc *s, char *out, size_t cap) {
  const char *nm = T(s->name), *ty = !strcmp(s->type, "movie") ? T("Films") : !strcmp(s->type, "series") ? T("Series") : s->type;
  if (!strcasecmp(s->name, f->name)) { snprintf(out, cap, "%s", *ty ? ty : nm); return; }
  char first[24]; snprintf(first, sizeof first, "%.*s", (int)strcspn(ty, " "), ty); /* ("Serie" of "Serie TV": said already) */
  if (!*ty || has_words(nm, first) || (!strcmp(s->type, "movie") && (has_words(nm, "Film") || has_words(nm, "Films") || has_words(nm, "Movies"))) || (!strcmp(s->type, "series") && has_words(nm, "Series"))) { snprintf(out, cap, "%s", nm); return; }
  snprintf(out, cap, "%s \xc2\xb7 %s", nm, ty); }
