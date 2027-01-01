/* tests/folders: Discover's folders (src/core/folders.c) from made-up addons shaped as the real ones, the wall and an open
   folder (src/screens/folders.c) by the remote's keys. Given a folder, it writes their pages there */
#define icon_draw svg_tick /* (here the logos are drawn from their own paths) */
#include "svg.h"
#undef icon_draw
void icon_draw(const char *name, float x, float y, float s, uint32_t c);
#include "core/addons.h"
#include "core/json.h"
#include "screens/folders.c"
#include "ui/platlogo.c"
#include "icons.h"
#include "words.h"
#include "real.h"
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { if (++fails < 30) { printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } } while (0)
static int italian = 1; static unsigned gen = 1; unsigned i18n_gen(void) { return gen; } const char *i18n_lang(void) { return italian ? "it" : "en"; }
const char *T(const char *k) { if (italian) for (size_t i = 0; i < sizeof IT / sizeof *IT; i++) if (!strcmp(IT[i][0], k)) return IT[i][1]; return k; }
/* ---- the logos ---- */
static const char *tiles = "corner"; const char *store_get(const char *k, const char *d) { return !strcmp(k, "platTiles") ? tiles : d; }
int icon_exists(const char *n) { for (size_t i = 0; i < sizeof IC / sizeof *IC; i++) if (!strcmp(IC[i].name, n)) return 1; return 0; }
void icon_draw(const char *name, float x, float y, float s, uint32_t c) { size_t i = 0; while (i < sizeof IC / sizeof *IC && strcmp(IC[i].name, name)) i++; CHECK(i < sizeof IC / sizeof *IC, "no icon %s", name); if (i == sizeof IC / sizeof *IC) return; keep('l', x, y, s, s);
  out("<path transform=\"translate(%.2f %.2f) scale(%.5f)\" d=\"%s\" fill=\"%s\"/>\n", x, y, s / IC[i].vb, IC[i].d, col(c)); }
/* ---- the app around it ---- */
Scr SCR = SCR_FOLD; TopNav topNav; static int toBar; void topnav_focus(void) { toBar++; topNav.active = 1; }
static char opened[SB_ID]; void app_open_item(const Item *it) { snprintf(opened, sizeof opened, "%s", it->id); }
void app_go(Scr s, const void *p, int noStack) { (void)noStack; SCR = s; if (s == SCR_FOLDER) folderScreen.enter(p); else if (s == SCR_FOLD) foldScreen.enter(p); topNav.active = 0; }
float app_hold_progress(void) { return 0; } static char bgNow[512]; static int bgAsked, bgWait; static double lastIn; float app_idle(void) { return (float)(nowT - lastIn); }
void bg_set(const char *u, int d, const char *a) { (void)a; bgAsked++; bgWait = d; snprintf(bgNow, sizeof bgNow, "%s", u); } void bg_clear(void) { bgNow[0] = 0; }
int taste_hidden(const char *id) { return !strcmp(id, "tt666"); } int taste_hide_list(ItemList *l) { int n = 0, was = l->n; for (int i = 0; i < l->n; i++) if (!taste_hidden(l->items[i].id)) l->items[n++] = l->items[i]; l->n = n; return was - n; }
void itemlist_free(ItemList *l) { if (l) { free(l->items); free(l); } } void itemlist_clear(ItemList *l) { free(l->items); l->items = NULL; l->n = 0; }
void sb_fill_item(Item *it, const cJSON *m, const char *type) { memset(it, 0, sizeof *it); snprintf(it->id, sizeof it->id, "%s", js_str(m, "id", "")); snprintf(it->type, sizeof it->type, "%s", js_str(m, "type", type)); snprintf(it->name, sizeof it->name, "%s", js_str(m, "name", ""));
  snprintf(it->poster, sizeof it->poster, "%s", js_str(m, "poster", "")); snprintf(it->background, sizeof it->background, "%s", js_str(m, "background", "")); const char *s = js_str(m, "posterShape", ""); it->shape = !strcmp(s, "landscape") ? 1 : !strcmp(s, "square") ? 2 : 0; }
const char *sb_bg_small(const Item *it, char *b, size_t cap) { snprintf(b, cap, "%s", it->background); return b; } const char *sb_bg_mid(const Item *it, char *b, size_t cap) { snprintf(b, cap, "%s", it->background); return b; } const char *sb_poster_of(const Item *it, char *b, size_t cap) { snprintf(b, cap, "%s", it->poster); return b; }
/* ---- drawing ---- */
void gfx_rrect_v(float x, float y, float w, float h, float r, uint32_t a, uint32_t b) { static int id; id++; out("<linearGradient id=\"g%d\" x2=\"0\" y2=\"1\"><stop offset=\"0\" stop-color=\"rgb(%u,%u,%u)\" stop-opacity=\"%.3f\"/><stop offset=\"1\" stop-color=\"rgb(%u,%u,%u)\" stop-opacity=\"%.3f\"/></linearGradient>\n",
  id, (a >> 16) & 255, (a >> 8) & 255, a & 255, (a >> 24) / 255.0, (b >> 16) & 255, (b >> 8) & 255, b & 255, (b >> 24) / 255.0); out("<rect x=\"%.1f\" y=\"%.1f\" width=\"%.1f\" height=\"%.1f\" rx=\"%.1f\" fill=\"url(#g%d)\"/>\n", x, y, w, h, r, id); }
void ph_box(float x, float y, float w, float h, float r) { keep('p', x, y, w, h); gfx_rrect(x, y, w, h, r, WHITE_A(18)); }
GLuint img_get_shaped(const char *u, int w, int h, float r, int fit) { (void)w; (void)h; (void)r; (void)fit; unsigned k = 7; for (; *u; u++) k = k * 31 + (unsigned char)*u; return k | 1; } int img_shaped_failed(const char *u, int w, int h, float r, int fit) { (void)w; (void)h; (void)r; (void)fit; return strstr(u, "broken") != NULL; }
int ph_picture(GLuint t, float x, float y, float w, float h, float r, uint32_t c) { (void)c; keep('i', x, y, w, h); gfx_rrect_v(x, y, w, h, r, 0xff000000u | (t * 2654435761u >> 9 & 0x7f7f7f), 0xff000000u | (t * 40503u >> 3 & 0x3f3f3f)); return 1; } /* (no pictures here: a colour for each) */
int text_wrap_count(const char *s, float mw, int max, int px, int wt, float tr) { int n = (int)ceilf(text_width(s, px, wt, tr) / mw); return n < 1 ? 1 : n > max ? max : n; }
int text_draw_wrapped(const char *s, float x, float y, float mw, int max, int px, int wt, uint32_t c, float tr, int al, float lh) { /* by words */
  char b[300]; snprintf(b, sizeof b, "%s", s); char *p = b; int n = text_wrap_count(s, mw, max, px, wt, tr); for (int i = 0; i < n && *p; i++) { char *e = p + strlen(p), sv = 0; if (i + 1 < n) while (e > p && (sv = *e, *e = 0, text_width(p, px, wt, tr) > mw)) { *e = sv; do e--; while (e > p && *e != ' '); } char *q = e; if (i + 1 >= n) sv = 0; *q = 0; text_draw(p, x, y + i * lh, px, wt, c, tr, mw, al); *q = sv; p = q + (sv == ' '); } return n; }
unsigned long long lift_key(const void *o, int i) { return (unsigned long long)(uintptr_t)o + (unsigned)i; } static struct { float x, y, w, h; int n; } foc;
float lift_begin(unsigned long long k, int f, float hold, float x, float y, float w, float h, float r) { (void)k; (void)hold; (void)r; if (f) { foc.x = x; foc.y = y + offY; foc.w = w; foc.h = h; foc.n++; gfx_ring_out(x, y, w, h, r, 5, WHITE_A(255)); } return 1; } void lift_end(unsigned long long k, float x, float y, float w, float h, float r) { (void)k; (void)x; (void)y; (void)w; (void)h; (void)r; }
void hold_trace_draw(float x, float y, float w, float h, float r, float p) { (void)x; (void)y; (void)w; (void)h; (void)r; (void)p; }
int card_draw_wh(const Item *it, float x, float y, float w, float h, int wide, int label, int load) { (void)wide; (void)load; ph_picture(img_get_shaped(it->id, 0, 0, 0, 0), x, y, w, h, 14, 0); keep('k', x, y, w, h); if (label) text_draw(it->name, x + 12, y + h - 40, 24, 600, WHITE_A(255), 0, w - 24, ALIGN_START); return 1; }
/* ---- the addons ---- */
static cJSON *addons; static int off = -1; cJSON *sb_addons(void) { return addons; } int sb_addon_on(const cJSON *a) { return off < 0 || a != cJSON_GetArrayItem(addons, off); }
#define CINE "{\"transportUrl\":\"https://v3-cinemeta.strem.io/manifest.json\",\"manifest\":{\"id\":\"com.linvo.cinemeta\",\"name\":\"Cinemeta\",\"resources\":[\"catalog\",\"meta\"],\"types\":[\"movie\",\"series\"],\"idPrefixes\":[\"tt\"],\"catalogs\":[" \
  "{\"type\":\"movie\",\"id\":\"top\",\"name\":\"Popular\",\"extra\":[{\"name\":\"genre\",\"options\":[\"Action\",\"Comedy\",\"Horror\",\"Sci-Fi\",\"Drama\",\"War\"]},{\"name\":\"search\"},{\"name\":\"skip\"}]}," \
  "{\"type\":\"series\",\"id\":\"top\",\"name\":\"Popular\",\"extra\":[{\"name\":\"genre\",\"options\":[\"Action\",\"Comedy\",\"Horror\",\"Drama\"]},{\"name\":\"skip\"}]}," \
  "{\"type\":\"movie\",\"id\":\"year\",\"name\":\"New\",\"extra\":[{\"name\":\"genre\",\"options\":[\"2026\",\"2025\"],\"isRequired\":true},{\"name\":\"skip\"}]}," \
  "{\"type\":\"movie\",\"id\":\"imdbRating\",\"name\":\"Featured\",\"extra\":[{\"name\":\"genre\",\"options\":[\"Action\",\"Comedy\"]},{\"name\":\"skip\"}]}]}}"
#define CAT(t, id, nm, ex) "{\"type\":\"" t "\",\"id\":\"" id "\",\"name\":\"" nm "\",\"extra\":[" ex "]}"
#define SK "{\"name\":\"skip\"}"
#define NONE "{\"name\":\"genre\",\"options\":[\"None\",\"Azione\"],\"isRequired\":true}," SK
#define AIOM_CATS CAT("movie", "streaming.nfx", "Netflix", NONE) "," CAT("series", "streaming.nfx", "Netflix", NONE) "," CAT("series", "streaming.amp", "Serie di Prime", SK) "," CAT("movie", "streaming.dnp", "Disney+", SK) "," \
  CAT("movie", "mdblist.77", "Max il cane", SK) "," CAT("movie", "mdblist.78", "Novità su HBO Max", SK) "," CAT("series", "streaming.nfk", "Netflix Kids", SK) "," \
  CAT("anime", "mal.airing", "In corso", SK) "," CAT("anime.series", "mal.upcoming", "In arrivo", SK) "," CAT("series", "tvdb.x", "Anime della stagione", SK) "," CAT("movie", "tvdb.x", "Anime della stagione", SK) "," \
  CAT("movie", "tmdb.top", "Popolari", "{\"name\":\"genre\",\"options\":[\"Azione\",\"Commedia\",\"Documentario\"]}," SK) "," CAT("series", "tmdb.top", "Popolari", "{\"name\":\"genre\",\"options\":[\"Azione\",\"Commedia\"]}," SK) "," \
  CAT("movie", "search", "Cerca", "{\"name\":\"search\",\"isRequired\":true}") "," CAT("tv", "live", "Canali", SK)
#define AIOM(more) "{\"transportUrl\":\"https://aiom.example/abc/manifest.json\",\"manifest\":{\"id\":\"aio\",\"name\":\"AIOMetadata\",\"resources\":[\"catalog\",\"meta\"],\"types\":[\"movie\",\"series\",\"anime\",\"collection\"],\"idPrefixes\":[\"tt\",\"aiom.collection\"],\"catalogs\":[" more AIOM_CATS "]}}"
#define COLLS "{\"type\":\"collection\",\"id\":\"aiom.collection.a\",\"name\":\"Le mie piattaforme\",\"extra\":[{\"name\":\"genre\",\"options\":[\"None\"],\"isRequired\":true}]},{\"type\":\"collection\",\"id\":\"aiom.collection.b\",\"name\":\"Per tutti\",\"extra\":[{\"name\":\"genre\",\"options\":[\"None\"],\"isRequired\":true}]},"
static void set(const char *js) { cJSON_Delete(addons); addons = cJSON_Parse(js); CHECK(addons, "the addons parse"); }
/* ---- what they answer, when pump() says ---- */
typedef struct { char url[600], type[16]; void (*cb)(ItemList *, int, void *); void (*mcb)(cJSON *, void *); void *ud; int page, most; } Ask; static Ask Q[200]; static int nq, asked, inFly, mostFly; static int empty; /* empty: a list with nothing for urls holding "tmdb" */
static void ask(const char *u, const char *t, void (*cb)(ItemList *, int, void *), void *ud, int page, int most) { CHECK(nq < 200, "a flood"); if (nq == 200) return; Ask *a = &Q[nq++]; memset(a, 0, sizeof *a); snprintf(a->url, sizeof a->url, "%s", u); snprintf(a->type, sizeof a->type, "%s", t); a->cb = cb; a->ud = ud; a->page = page; a->most = most; asked++; if (nq > mostFly) mostFly = nq; }
void sb_catalog_url(const char *u, const char *t, int n, void (*cb)(ItemList *, int, void *), void *ud) { ask(u, t, cb, ud, 0, n); }
void sb_catalog(const CatalogDef *d, void (*cb)(ItemList *, int, void *), void *ud) { ask(d->url, d->type, cb, ud, 0, 16); }
void sb_catalog_page(const CatalogDef *d, int skip, void (*cb)(ItemList *, int, void *), void *ud) { ask(d->url, d->type, cb, ud, skip, 200); }
void sb_meta(const char *t, const char *id, void (*cb)(cJSON *, void *), void *ud) { CHECK(!strcmp(t, "collection"), "a folder is asked as one"); ask(id, t, NULL, ud, 0, 0); if (nq) Q[nq - 1].mcb = cb; }
static ItemList *list(const Ask *a) { ItemList *l = calloc(1, sizeof *l); l->items = calloc(300, sizeof(Item));
  if (!strcmp(a->type, "collection")) { const char *nm[] = { "Netflix", "Da vedere stasera", "Supereroi" }; int two = strstr(a->url, "collection.b") != NULL; for (int i = 0; i < (two ? 2 : 3); i++) { Item *it = &l->items[l->n++]; snprintf(it->id, sizeof it->id, "aiom.collection:%s:%d", two ? "b" : "a", i); snprintf(it->type, sizeof it->type, "collection"); snprintf(it->name, sizeof it->name, "%s", two ? (i ? "Festa" : "Bambini") : nm[i]); it->shape = two ? 0 : 1; if (two || i != 1) snprintf(it->poster, sizeof it->poster, "https://p.example/%d.jpg", i); } l->total = l->n; return l; }
  if ((empty && strstr(a->url, "tmdb")) || a->page >= 120) return l;
  int land = strstr(a->url, "streaming.amp") != NULL; for (int i = a->page; i < a->page + (a->page ? 60 : 16); i++) { Item *it = &l->items[l->n++]; snprintf(it->id, sizeof it->id, "tt%d", i == 3 ? 666 : i + 1); snprintf(it->type, sizeof it->type, "%s", a->type); snprintf(it->name, sizeof it->name, "Titolo %d", i + 1); if (i) snprintf(it->background, sizeof it->background, "https://b.example/%d.jpg", i + 1); it->shape = land; } l->total = a->page ? l->n : 100; return l; }
static void pump(void) { Ask b[200]; int n = nq; memcpy(b, Q, sizeof b); nq = 0; for (int i = 0; i < n; i++) if (b[i].mcb) { cJSON *m = NULL;
      if (strstr(b[i].url, ":a:0")) m = cJSON_Parse("{\"id\":\"aiom.collection:a:0\",\"name\":\"Netflix\",\"collection\":{\"items\":[{\"id\":\"aiom.collection:a:9\",\"type\":\"collection\",\"name\":\"Originali\",\"poster\":\"https://p.example/9.jpg\",\"posterShape\":\"landscape\"},{\"id\":\"aiom.collection:a:8\",\"type\":\"collection\",\"name\":\"Premi\",\"posterShape\":\"landscape\"}],"
        "\"sources\":[{\"type\":\"movie\",\"catalogId\":\"streaming.nfx\"},{\"type\":\"series\",\"catalogId\":\"streaming.nfx\",\"genre\":\"Azione\",\"name\":\"Netflix \xc2\xb7 Azione\"},{\"type\":\"series\",\"catalogId\":\"gone\"}]}}");
      else if (strstr(b[i].url, ":a:9")) m = cJSON_Parse("{\"id\":\"aiom.collection:a:9\",\"collection\":{\"sources\":[{\"type\":\"series\",\"catalogId\":\"streaming.amp\"}]}}");
      else if (strstr(b[i].url, ":b:")) m = cJSON_Parse("{\"id\":\"x\",\"collection\":{}}"); b[i].mcb(m, b[i].ud); cJSON_Delete(m); } else b[i].cb(list(&b[i]), b[i].page ? -1 : 0, b[i].ud); /* (a page: whether there is more is not said) */ }
/* ---- every service, on tiles of both shapes ---- */
static const char *const MORE[] = { "Peacock", "Discovery+", "Canal+", "Criterion Channel", "Curiosity Stream", "BET+", "Videoland", "\xc3\x89toile" };
#define NALL (NLOGO + (int)(sizeof MORE / sizeof *MORE))
static const char *svc(int i) { return i < NLOGO ? LOGO[i].name : MORE[i - NLOGO]; }
static void inside(const char *nm, float x, float y, float w, float h, int corner) { /* what was drawn since nbox was 0: whole, off the edges; in a corner, clear of the cut */
  float s = w > h ? w * 0.48f : w * 0.62f, sy = s * 85 / 135; int seen = 0;
  for (int i = 0; i < nbox; i++) { float l = box[i].x, t = box[i].y, bw = box[i].w, bh = box[i].h; if (box[i].what == 'l') { if (corner && !seen && i < 2) continue; float r = 1; for (int k = 0; k < NLOGO; k++) if (!strcmp(LOGO[k].name, nm)) r = !corner && LOGO[k].word ? LOGO[k].wr : LOGO[k].mr; if (!strcmp(nm, "Paramount+") && !corner && !seen) r = LOGO[6].wr;
      else if (!corner && !strcmp(nm, "Paramount+")) r = LOGO[6].mr; float cw = r > 1 ? bw : bw * r, ch = r > 1 ? bh / r : bh; l += (bw - cw) / 2; t += (bh - ch) / 2; bw = cw; bh = ch; } else if (box[i].what == 't') { t += bh * 0.23f; bh *= 0.53f; } else continue;
    seen++; CHECK(l >= x + 5 && t >= y + 5 && l + bw <= x + w - 5 && t + bh <= y + h - 5, "%s: %.0f %.0f, %.0f x %.0f, out of its tile", nm, l - x, t - y, bw, bh);
    if (corner) CHECK((l + bw - x) / s + (t + bh - y) / sy <= 1.0f, "%s: over the cut (%.2f)", nm, (l + bw - x) / s + (t + bh - y) / sy); else CHECK(bh >= 12 && (bw >= 40 || nbox > 1), "%s: small (%.0f x %.0f)", nm, bw, bh); }
  CHECK(seen, "%s: nothing drawn", nm); }
static void logos(const char *dir) { char p[400];
  for (int pg = 0; pg < 4; pg++) { static const char *const N[] = { "logo-corner", "logo-end", "logo-corner-tall", "logo-end-tall" }; int tall = pg > 1; float w = tall ? 205 : 281, h = tall ? 307 : 158; snprintf(p, sizeof p, "%s/%s.svg", dir ? dir : "", N[pg]); svg_open(dir ? p : NULL);
    for (int i = 0; i < NALL; i++) { float x = 62 + i % (tall ? 8 : 6) * (w + 22), y = 40 + i / (tall ? 8 : 6) * (h + 22); uint32_t tint = 0xff33408eu; gfx_rrect_v(x, y, w, h, 14, 0xff8a7a66u, 0xff2a3a44u); nbox = 0;
      if (pg & 1) plat_play(svc(i), tint, x, y, w, h, 14, 1, 1); else plat_corner(svc(i), tint, x, y, w, h); inside(svc(i), x, y, w, h, !(pg & 1)); }
    svg_close(); }
  static const char *const WHO[] = { "Netflix", "HBO Max", "Disney+", "Paramount+", "MUBI", "Peacock", "Crunchyroll" }; static const float AT[] = { 0.06f, 0.16f, 0.32f, 0.50f, 0.66f, 1 };
  snprintf(p, sizeof p, "%s/logo-play.svg", dir ? dir : ""); svg_open(dir ? p : NULL); for (int i = 0; i < 7; i++) for (int k = 0; k < 6; k++) { float x = 62 + k * 303, y = 16 + i * 152; gfx_rrect_v(x, y, 250, 141, 14, 0xff8a7a66u, 0xff2a3a44u); plat_play(WHO[i], 0xff6a5a10u, x, y, 250, 141, 14, AT[k], 1); } svg_close();
  snprintf(p, sizeof p, "%s/logo-studio.svg", dir ? dir : ""); svg_open(dir ? p : NULL); { static const char *const V[] = { "corner", "play", "none" }; for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) plat_sample(V[i], 62 + 420 * i, 40 + 240 * k, 380, 214, k ? k * 0.8f : -0.2f, 1); icon_draw("st_plats", 1500, 60, 120, 0xffffffffu); } svg_close();
  for (int i = 0; i < NALL; i++) for (int k = 0; k <= 200; k++) { svg_open(NULL); int c = ncl, o = noff; plat_play(svc(i), 1, 0, 0, 281, 158, 14, k / 200.0f, 1); CHECK(ncl == c && noff == o, "%s: what it pushed", svc(i)); } }
/* ---- walking about ---- */
static Screen *S(void) { return SCR == SCR_FOLDER ? &folderScreen : &foldScreen; }
static void rest(int answers) { for (int i = 0; i < 40; i++) { nowT += 0.05; S()->tick(0.05f); if (answers) pump(); } }
static void show(const char *dir, const char *name) { char p[400]; snprintf(p, sizeof p, "%s/%s.svg", dir ? dir : "", name); svg_open(dir ? p : NULL); nhit = 0; foc.n = 0; S()->draw(); svg_close(); /* 1 focus at most, whole, in view; no words over the tiles' edges */
  CHECK(foc.n <= 1, "%s: %d focused", name, foc.n); if (foc.n) CHECK(foc.x >= 40 && foc.x + foc.w <= 1880 && foc.y >= 120 && foc.y + foc.h <= 1072, "%s: the focus at %.0f %.0f, %.0f x %.0f", name, foc.x, foc.y, foc.w, foc.h); }
static int K(int k) { lastIn = nowT; int r = S()->key(k); rest(0); show(NULL, "a key"); return r; }
static Fold *find(FoldSec *s, const char *nm) { for (int i = 0; s && i < s->n; i++) if (!strcmp(s->f[i].name, nm)) return &s->f[i]; return NULL; }
static FoldSec *sec(int kind) { int n; FoldSec *s = folds(&n); for (int i = 0; i < n; i++) if (s[i].kind == kind) return &s[i]; return NULL; }
static void go_to(int kind, const char *nm) { FoldSec *s = sec(kind); Fold *f = find(s, nm); CHECK(f, "%s is there", nm); if (!f) return; W.pill = 0; W.sec = (int)(s - W.s); W.idx = (int)(f - s->f); rest(1); }
int main(int argc, char **argv) {
  const char *dir = argc > 1 ? argv[1] : NULL; char t[200]; Fold *f; static CatalogDef d;
  /* only Cinemeta: its genres and its lists */
  set("[" CINE "]"); CHECK(folds_refresh() == 1 && folds_refresh() == 0, "made once"); CHECK(!sec(FS_PLAT) && !sec(FS_ANIME) && !sec(FS_COLL) && sec(FS_GENRE) && sec(FS_ADDON), "its sections");
  CHECK(sec(FS_GENRE)->n == 6, "%d genres", sec(FS_GENRE)->n); f = find(sec(FS_GENRE), "War"); CHECK(f && f->n == 1, "War: films alone"); f = find(sec(FS_GENRE), "Action"); CHECK(f && f->n == 2, "Action: films and series, not Featured's again"); CHECK(sec(FS_ADDON)->n == 1 && sec(FS_ADDON)->f[0].n == 4, "all its lists");
  /* with AIOMetadata's catalogs */
  set("[" CINE "," AIOM("") "]"); CHECK(folds_refresh() == 1, "another addon: made again"); FoldSec *p = sec(FS_PLAT); CHECK(p && p->n == 5, "%d services", p ? p->n : 0);
  f = find(p, "Netflix"); CHECK(f && f->n == 2, "Netflix: films and series"); CHECK(find(p, "Netflix Kids") && find(p, "Disney+") && find(p, "HBO Max"), "by code and by name"); f = find(p, "Prime Video"); CHECK(f && f->n == 1, "by its code, whatever its name");
  if (f) { fold_row_title(f, &f->src[0], t, sizeof t); CHECK(!strcmp(t, "Serie di Prime"), "\"%s\"", t); } f = find(p, "Netflix"); if (f) { fold_row_title(f, &f->src[0], t, sizeof t); CHECK(!strcmp(t, "Film"), "\"%s\"", t); }
  FoldSec *an = sec(FS_ANIME); CHECK(an && an->n == 3, "%d anime", an ? an->n : 0); f = find(an, "Anime della stagione"); CHECK(f && f->n == 2, "one name, both lists");
  f = find(sec(FS_GENRE), "Action"); CHECK(f && f->n == 4 && !strcmp(f->src[0].genre, "Action") && !strcmp(f->src[2].genre, "Azione"), "each addon's own word for it"); if (f) { fold_row_title(f, &f->src[0], t, sizeof t); CHECK(!strcmp(t, "Popolari \xc2\xb7 Film"), "\"%s\"", t); }
  CHECK(find(sec(FS_GENRE), "Documentary"), "a genre only the other has"); f = find(sec(FS_ADDON), "AIOMetadata"); CHECK(f && f->n == 3, "what is left: Max il cane and Popolari, no search, no channels (%d)", f ? f->n : 0);
  CHECK(sb_disc_def_at(1, 0, "", &d) && !strcmp(d.url, "https://aiom.example/abc/catalog/movie/streaming.nfx/genre=None.json"), "%s", d.url); CHECK(sb_disc_def_at(1, 0, "Azione", &d) && !strcmp(d.url, "https://aiom.example/abc/catalog/movie/streaming.nfx/genre=Azione.json"), "%s", d.url); CHECK(!sb_disc_def_at(1, 99, "", &d) && !sb_disc_def_at(7, 0, "", &d), "gone");
  off = 1; CHECK(folds_refresh() && !sec(FS_PLAT) && !sb_disc_def_at(1, 0, "", &d), "an addon switched off"); off = -1; folds_refresh();
  /* the wall */
  foldScreen.enter(NULL); show(dir, "folders-start"); CHECK(foc.n == 1 && !nq, "something focused, nothing asked before a tick"); rest(0); CHECK(nq == 2, "two covers at a time (%d)", nq); rest(1); CHECK(mostFly <= 2, "%d at once", mostFly); show(dir, "folders");
  { int own = 0, seen = 0; for (int i = 0; i < W.ncov; i++) { int dup = 0; if (W.cov[i].st != 2) { CHECK(!W.cov[i].st, "one in view with none"); continue; } seen++; for (int j = 0; j < i; j++) dup |= !strcmp(W.cov[i].id, W.cov[j].id); own += !dup; } CHECK(seen >= 15 && own == 14, "%d pictures among %d folders: all there are", own, seen); for (int i = 0; i < W.ncov; i++) CHECK(strcmp(W.cov[i].id, "tt666") && (W.cov[i].st != 2 || W.cov[i].art[0]), "not one marked Not for me, nor without a picture"); }
  K(K_LEFT); CHECK(nudged, "the edge"); K(K_UP); CHECK(W.pill, "up: every catalog"); show(dir, "folders-all"); K(K_UP); CHECK(toBar == 1, "then the bar"); topNav.active = 0; K(K_OK); CHECK(SCR == SCR_DISC, "opened"); SCR = SCR_FOLD; foldScreen.enter(NULL); K(K_DOWN); CHECK(!W.pill, "back on the tiles");
  { int n = 0, last = -1; while (n < 40) { int r = row_at(W.sec, W.idx); CHECK(r > last, "down a row"); last = r; int was = W.sec * 100 + W.idx; K(K_DOWN); if (W.sec * 100 + W.idx == was) break; n++; } CHECK(last == W.nr - 1, "to the last row"); rest(1); show(dir, "folders-end"); CHECK(K(K_BACK) == 1 && !row_at(W.sec, W.idx), "back: the top"); CHECK(K(K_BACK) == 0, "then the bar"); }
  /* the logos: in the corner, or opening once each time the highlight comes */
  logos(dir); { FoldSec *s = sec(FS_PLAT); for (int i = 0; s && i < s->n; i++) CHECK(s->f[i].plat && !strcmp(s->f[i].plat, s->f[i].name), "%s is a service", s->f[i].name); s = sec(FS_GENRE); for (int i = 0; s && i < s->n; i++) CHECK(!s->f[i].plat, "%s is none", s->f[i].name); }
  go_to(FS_PLAT, "Netflix"); show(NULL, "corners"); { int n = 0; for (int i = 0; i < nbox; i++) n += box[i].what == 'l'; CHECK(n >= 15 && P.on < 0, "five corners, nothing playing (%d)", n); }
  tiles = "none"; rest(0); show(dir, "folders-plain"); { int n = 0; for (int i = 0; i < nbox; i++) n += box[i].what == 'l'; CHECK(!n, "pictures alone"); }
  tiles = "play"; S()->tick(0.016f); { int me = W.sec * 4096 + W.idx; CHECK(P.on == me && P.play.on, "it starts"); for (int i = 0; i < 40; i++) S()->tick(0.016f); show(dir, "folders-play"); CHECK(P.play.on, "still going"); for (int i = 0; i < 70; i++) S()->tick(0.016f); CHECK(P.on == me && !P.play.on, "done after %.1f s", 111 * 0.016f);
    for (int i = 0; i < 2000; i++) { S()->tick(0.016f); CHECK(!P.play.on, "again, by itself"); } show(dir, "folders-played"); S()->key(K_RIGHT); S()->tick(0.016f); CHECK(P.on == me + 1 && P.play.on && P.off == me && P.leave.on, "the next one starts, this one goes"); show(NULL, "between two"); for (int i = 0; i < 30; i++) S()->tick(0.016f); CHECK(!P.leave.on, "gone");
    S()->key(K_LEFT); S()->tick(0.016f); CHECK(P.on == me && P.play.on && timer_x(&P.play) < 0.05f, "back on it: once more, from the start"); topNav.active = 1; S()->tick(0.016f); CHECK(P.on < 0 && P.leave.on, "up to the bar: it goes"); topNav.active = 0; S()->tick(0.016f); CHECK(P.on == me && P.off < 0, "and back");
    go_to(FS_GENRE, "Action"); CHECK(P.on < 0, "a genre has none"); foldScreen.enter(NULL); CHECK(P.on < 0, "the wall opened again"); } tiles = "corner"; rest(0);
  /* a folder of two catalogs */
  go_to(FS_PLAT, "Netflix"); nq = 0; asked = 0; K(K_OK); CHECK(SCR == SCR_FOLDER && F.nrow == 2 && bgNow[0], "open, over its cover"); show(dir, "folder-wait"); CHECK(asked == 2, "its two lists asked (%d)", asked); rest(1); show(dir, "folder"); CHECK(F.row[0].items.n == 15, "%d: the one marked Not for me left out", F.row[0].items.n);
  /* the backdrop behind it goes with the highlight */
  K(K_RIGHT); CHECK(!strcmp(bgNow, "https://b.example/2.jpg"), "the second title's: %s", bgNow); K(K_RIGHT); CHECK(!strcmp(bgNow, "https://b.example/3.jpg"), "the third's: %s", bgNow);
  { int was = bgAsked; rest(1); CHECK(bgAsked == was, "asked once"); for (int i = 0; i < 6; i++) { lastIn = nowT; folderScreen.key(i % 2 ? K_LEFT : K_RIGHT); nowT += 0.1; folderScreen.tick(0.1f); } CHECK(bgAsked == was, "none while it runs");
    lastIn = nowT; folderScreen.key(K_RIGHT); nowT += 0.25; folderScreen.tick(0.1f); CHECK(bgAsked == was + 1 && bgWait > 100 && bgWait < 200, "at rest: 0.4 s after the move (%d ms more)", bgWait); K(K_LEFT);
    K(K_DOWN); CHECK(F.r == 1 && !strcmp(bgNow, F.f.bg) && strcmp(bgNow, "https://b.example/3.jpg"), "a title with no picture: the folder's, not the one before (%s)", bgNow); K(K_UP); CHECK(!strcmp(bgNow, "https://b.example/3.jpg"), "and back: %s", bgNow); }
  K(K_OK); CHECK(!strcmp(opened, "tt3"), "%s", opened); { snprintf(bgNow, sizeof bgNow, "a title page's"); int was = F.gen; folderScreen.enter(NULL); CHECK(!strcmp(bgNow, "https://b.example/3.jpg") && !bgWait, "its backdrop again, at once: %s", bgNow); CHECK((int)F.gen == was && F.row[0].col == 2, "back from a title: as it was"); } { int was = F.gen; folderScreen.enter(NULL); CHECK((int)F.gen == was && F.row[0].col == 2, "back from a title: as it was"); }
  for (int i = 0; i < 60; i++) { folderScreen.key(K_RIGHT); rest(1); } CHECK(F.row[0].items.n == 75 && F.row[0].col == 62, "it goes on (%d, at %d)", F.row[0].items.n, F.row[0].col); show(NULL, "far along"); for (int i = 0; i < 80; i++) { folderScreen.key(K_RIGHT); rest(1); } CHECK(!F.row[0].more && F.row[0].items.n == 135 && F.row[0].col == 134, "to its end (%d of %d)", F.row[0].col, F.row[0].items.n);
  K(K_DOWN); CHECK(F.r == 1, "the second row"); show(dir, "folder-down"); K(K_UP); K(K_UP); CHECK(toBar == 2, "the bar"); topNav.active = 0; CHECK(K(K_BACK) == 0, "out"); SCR = SCR_FOLD; foldScreen.enter(NULL); CHECK(!strcmp(W.s[W.sec].f[W.idx].name, "Netflix"), "the wall as it was");
  /* of one: a grid, wide pictures as they come */
  go_to(FS_PLAT, "Prime Video"); K(K_OK); show(NULL, "a grid on its way"); rest(1); CHECK(fd_grid() && F.row[0].shape == 1, "a grid"); show(dir, "folder-grid-wide"); K(K_BACK); SCR = SCR_FOLD;
  go_to(FS_ANIME, "In corso"); K(K_OK); rest(1); K(K_DOWN); CHECK(F.row[0].col == 7, "a line down"); show(dir, "folder-grid"); for (int i = 0; i < 30; i++) { folderScreen.key(K_DOWN); rest(1); } show(NULL, "far down"); CHECK(F.row[0].items.n == 135 && F.row[0].col / 7 == 134 / 7 && !F.row[0].more, "to the end (%d of %d)", F.row[0].col, F.row[0].items.n); SCR = SCR_FOLD;
  /* a list with nothing in it goes */
  empty = 1; go_to(FS_GENRE, "Action"); K(K_OK); rest(1); show(NULL, "two empty"); CHECK(fd_step(1, 1) < 0 && F.nrow == 4, "empty rows are not stopped at"); SCR = SCR_FOLD; go_to(FS_GENRE, "Documentary"); K(K_OK); rest(1); show(dir, "folder-empty"); K(K_DOWN); K(K_RIGHT); K(K_OK); K(K_UP); topNav.active = 0; empty = 0; SCR = SCR_FOLD;
  /* the wall and a folder, right to left */
  rtlOn = 1; foldScreen.enter(NULL); rest(1); show(dir, "folders-rtl"); go_to(FS_PLAT, "Netflix"); K(K_OK); rest(1); show(NULL, "a folder"); rtlOn = 0; SCR = SCR_FOLD;
  /* collections made in the addon: first, and no services or anime made here */
  set("[" CINE "," AIOM(COLLS) "]"); nq = 0; foldScreen.enter(NULL); CHECK(sec(FS_COLL) && !sec(FS_PLAT) && !sec(FS_ANIME) && sec(FS_GENRE), "their owner's"); f = find(sec(FS_ADDON), "AIOMetadata"); CHECK(f && f->n == 13, "all the rest under the addon (%d)", f ? f->n : 0);
  rest(0); show(dir, "collections-wait"); rest(1); show(dir, "collections"); CHECK(W.s[0].f[0].plat && !W.s[0].f[1].plat, "an owner's Netflix wears its logo too"); CHECK(W.s[0].n == 3 && W.s[1].n == 2 && W.sec == 0 && W.idx == 0, "their folders, the first one focused (%d, %d)", W.sec, W.idx); go_to(FS_COLL, "Netflix"); K(K_OK); CHECK(F.loading, "asked for"); show(NULL, "a folder on its way"); rest(1); CHECK(F.nsub == 2 && F.f.n == 2, "its folders and its lists, not the one that is gone (%d, %d)", F.nsub, F.f.n); show(dir, "collection-folder");
  CHECK(!strcmp(F.row[2].title, "Netflix \xc2\xb7 Azione \xc2\xb7 Serie TV") || !strcmp(F.row[2].title, "Netflix \xc2\xb7 Azione"), "%s", F.row[2].title); K(K_OK); rest(1); CHECK(F.depth == 1 && fd_grid(), "a folder in it"); show(NULL, "inside"); CHECK(K(K_BACK) == 1 && F.depth == 0, "back to it"); rest(1); CHECK(F.nsub == 2 && F.r == 0 && F.row[0].col == 0, "as it was"); CHECK(K(K_BACK) == 0, "then the wall"); SCR = SCR_FOLD;
  { FoldSec *s = sec(FS_COLL) + 1; W.sec = 1; W.idx = 1; rest(1); K(K_OK); rest(1); CHECK(!F.nrow, "an empty folder"); show(NULL, "an empty folder"); K(K_DOWN); K(K_OK); K(K_BACK); SCR = SCR_FOLD; (void)s; }
  { Item it; memset(&it, 0, sizeof it); snprintf(it.type, sizeof it.type, "movie"); snprintf(it.id, sizeof it.id, "tt1"); CHECK(!folder_open_item(&it), "a title is not a folder"); snprintf(it.type, sizeof it.type, "collection"); CHECK(!folder_open_item(&it) || SCR == SCR_FOLDER, "asked of the addon that has it"); SCR = SCR_FOLD;
    snprintf(it.id, sizeof it.id, "coll:10"); CHECK(!folder_open_item(&it), "a film's collection keeps its page"); snprintf(it.id, sizeof it.id, "aiom.collection:a:0"); snprintf(it.name, sizeof it.name, "Netflix"); CHECK(folder_open_item(&it) && SCR == SCR_FOLDER, "from a row on Home"); rest(1); CHECK(F.nsub == 2 && F.f.n == 2 && F.f.ai == 1, "the same folder"); CHECK(K(K_BACK) == 0, "back where it was"); SCR = SCR_FOLD; }
  /* the addon taken away while a folder is open and lists are on their way */
  go_to(FS_COLL, "Netflix"); S()->key(K_OK); set("[" CINE "]"); rest(1); show(NULL, "its addon gone"); SCR = SCR_FOLD; foldScreen.enter(NULL); rest(1); show(NULL, "the wall without it"); CHECK(!sec(FS_COLL), "gone");
  set("[]"); foldScreen.enter(NULL); rest(1); show(NULL, "no addons"); K(K_DOWN); K(K_OK); K(K_UP); CHECK(W.pill, "every catalog, still");
  fd_clear(); while (F.depth) fold_free(&F.back[--F.depth].f); fold_free(&F.f); free(W.cov); W.cov = NULL; W.ncov = 0; set("[" CINE "]"); cJSON_Delete(addons); addons = NULL; folds_refresh();
  printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
