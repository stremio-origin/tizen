/* tests/topbar: the top bar's tabs (src/ui/navtab.c) as words, icons and both: inside their pills, clear of the corners,
   in every language and right to left */
#define icon_draw svg_tick /* (here the icons are drawn from their own paths) */
#include "svg.h"
#undef icon_draw
void icon_draw(const char *name, float x, float y, float s, uint32_t c);
#include "words.h"
#include "ui/navtab.c"
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { if (++fails < 30) { printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } } while (0)
static const char *val = ""; const char *store_get(const char *k, const char *def) { return !strcmp(k, "topBar") && *val ? val : def; }
const char *T(const char *k) { return k; } const char *i18n_lang(void) { return "en"; }
void icon_draw(const char *name, float x, float y, float s, uint32_t c) {
  size_t i = 0; while (i < sizeof IC / sizeof *IC && strcmp(IC[i].name, name)) i++; CHECK(i < sizeof IC / sizeof *IC, "no icon %s", name); if (i == sizeof IC / sizeof *IC) return;
  keep('c', x, y, s, s); out("<g transform=\"translate(%.1f %.1f) scale(%.4f)\"><path d=\"%s\" fill=\"none\" stroke-linecap=\"round\" stroke-linejoin=\"round\" stroke-width=\"%.2f\" stroke=\"%s\"/></g>\n", x, y, s / 24, IC[i].d, IC[i].sw, stk(c)); }
#define SIDE 300.0f /* the widest corner pill (a profile and the clock) with its margin and the air by it */
static float X[NAVTAB_N], W[NAVTAB_N]; static const int BOLD[NAVTAB_N] = { 0, 1, 0 };
static void bar(const char *const *lb, int rtl, int at) {
  navtab_layout(lb, BOLD, 1920 - 2 * SIDE, rtl, X, W); float a = 1e9f, b = 0; for (int i = 0; i < NAVTAB_N; i++) { a = fminf(a, X[i]); b = fmaxf(b, X[i] + W[i]); }
  if (at) gfx_offset_push(0, (float)at); gfx_rrect(a - 8, 11, b - a + 16, 78, 39, WHITE_A(24)); gfx_rrect(X[1], 19, W[1], 62, 31, col_alpha(ACC, 0.5f));
  for (int i = 0; i < NAVTAB_N; i++) navtab_draw(i, lb[i], X[i], W[i], rtl, (float)BOLD[i]); if (at) gfx_offset_pop(); }
static void settle(const char *v) { val = v; for (int i = 0; i < 60; i++) navtab_tick(1 / 60.0f); CHECK(!navtab_tick(1 / 60.0f), "at rest"); }
static void look(const char *lang, const char *const *lb, const char *v, int rtl) {
  int icons = strcmp(v, "words") != 0, words = strcmp(v, "icons") != 0; nbox = 0; bar(lb, rtl, 0); int nc = 0, nt = 0;
  for (int i = 0; i < nbox; i++) { int in = 0; nc += box[i].what == 'c'; nt += box[i].what == 't'; if (box[i].what != 'c' && box[i].what != 't') continue;
    for (int t = 0; t < NAVTAB_N; t++) in |= box[i].x >= X[t] + 10 && box[i].x + box[i].w <= X[t] + W[t] - 10; CHECK(in, "%s, %s: %.0f to %.0f outside its tab", lang, v, box[i].x, box[i].x + box[i].w);
    for (int j = 0; j < i; j++) if (box[j].what == 'c' || box[j].what == 't') CHECK(box[i].x >= box[j].x + box[j].w + 6 || box[j].x >= box[i].x + box[i].w + 6, "%s, %s: two on each other", lang, v); }
  CHECK(nc == NAVTAB_N * icons && nt == NAVTAB_N * words, "%s, %s: %d icons, %d words", lang, v, nc, nt);
  for (int t = 0; t < NAVTAB_N; t++) CHECK(X[t] >= SIDE - 1 && X[t] + W[t] <= 1921 - SIDE, "%s, %s: over the corners (%.0f to %.0f)", lang, v, X[t], X[t] + W[t]);
  CHECK(rtl ? X[0] > X[2] : X[0] < X[2], "%s: their order", lang);
  if (icons && words) for (int i = 0; i + 1 < nbox; i++) if (box[i].what == 'c' && box[i + 1].what == 't') CHECK(rtl ? box[i].x > box[i + 1].x : box[i].x < box[i + 1].x, "%s: the icon first", lang); }
int main(int argc, char **argv) {
  static const char *const V[3] = { "words", "icons", "both" }; int nl = (int)(sizeof LG / sizeof *LG), it = 0; CHECK(nl > 20, "%d languages", nl);
  CHECK(navtab_tick(0) == 1 && navtab_tick(1) == 0, "nothing chosen: words, at once"); look("start", LG[0] + 1, "words", 0);
  for (int v = 0; v < 3; v++) { settle(V[v]); for (int l = 0; l < nl; l++) { look(LG[l][0], LG[l] + 1, V[v], !strcmp(LG[l][0], "ar") || !strcmp(LG[l][0], "fa")); if (!strcmp(LG[l][0], "it")) it = l; } }
  /* from one to another: the widths move on evenly, no jump */
  for (int a = 0; a < 3; a++) for (int b = 0; b < 3; b++) { if (a == b) continue; settle(V[a]); bar(LG[it] + 1, 0, 0); float was = W[2], first = was, most = 0; val = V[b]; int n = 0; while (navtab_tick(1 / 60.0f) && n < 60) { n++; bar(LG[it] + 1, 0, 0); most = fmaxf(most, fabsf(W[2] - was)); was = W[2]; }
    settle(V[b]); bar(LG[it] + 1, 0, 0); CHECK(n > 5 && n < 30, "%d frames", n); CHECK(fabsf(W[2] - was) < 0.5f, "it ends where it rests"); CHECK(most < 0.45f * fabsf(W[2] - first) + 1, "%s to %s: a jump of %.0f in %.0f", V[a], V[b], most, fabsf(W[2] - first)); }
  settle("nonsense"); look("unknown", LG[it] + 1, "words", 0);
  if (argc > 1) { char p[400]; snprintf(p, sizeof p, "%s/topbar.svg", argv[1]); svg_open(p); for (int v = 0; v < 3; v++) { settle(V[v]); bar(LG[it] + 1, 0, 60 + 130 * v); }
    for (int l = 0, y = 500; l < nl; l++) if (!strcmp(LG[l][0], "fr") || !strcmp(LG[l][0], "ar") || !strcmp(LG[l][0], "de") || !strcmp(LG[l][0], "es")) { bar(LG[l] + 1, !strcmp(LG[l][0], "ar"), y); y += 130; } svg_close(); }
  printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
