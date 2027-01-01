/* tests/srcfilters: the filters' row over the sources (src/screens/streams.c), in every language that has its words and
   right to left: the button focused is always in sight. Given a folder, it writes the row there */
#include "svg.h"
#include "words.h"
#include "core/srcsift.h"
#include "core/stremio.h"
#include "screens/sheet.h"
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { if (++fails < 40) { printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } } while (0)
static int lg; const char *T(const char *k) { for (int i = 0; i < NKEYS; i++) if (!strcmp(KEYS[i], k)) return WORDS[lg][i]; CHECK(0, "no words for %s", k); return k; }
const char *T1(const char *en, const char *k, const char *v) { static char b[4][300]; static int q; q = (q + 1) & 3; char f[40]; snprintf(f, sizeof f, "{%s}", k); const char *t = T(en), *p = strstr(t, f); if (!p) { CHECK(0, "%s", t); return t; } snprintf(b[q], 300, "%.*s%s%s", (int)(p - t), t, v, p + strlen(f)); return b[q]; }
/* the filters */
uint32_t acc_a(float a) { return col_alpha(ACC, a); }
#define LW 700.0f
#define FILT_H 46.0f
#define NFILT 5
static struct { int open, zone, all, hid, filtIdx; Sift sf; QT filtX; Nudge nudge; } S; static const char *aud = "it"; const char *sift_lang(void) { return "ita"; } const char *best_lang_two(const char *c) { (void)c; return aud; } const char *i18n_lang_name(const char *c) { return !strcmp(c, "it") ? "Italiano" : "Portugu\xc3\xaas (Brasil)"; }
static void filt_focus(int i, int b) { (void)b; S.filtIdx = i; } static void filt_act(int i, int b) { (void)i; (void)b; }
#include "filters.h"
static const char *dir; static char path_[400]; static const char *path(const char *n) { snprintf(path_, sizeof path_, "%s/sources-%s-%s%s.svg", dir ? dir : "", n, LG[lg], rtlOn ? "-rtl" : ""); return dir ? path_ : NULL; }
static void t_filters(void) {
  for (int v = 0; v < 4; v++) { memset(&S, 0, sizeof S); S.open = 1; S.zone = 3; aud = v == 2 ? "pt" : "it"; S.sf = (Sift){ v != 1, v > 0, v == 1 ? 2160 : v == 2 ? 1080 : 0, v ? 20 : 0 }; S.hid = v ? 128 : 0; S.all = v == 3; S.filtIdx = v == 0 ? 0 : v == 1 ? 1 : filt_n() - 1; CHECK(filt_n() == (v ? 5 : 4), "the last one only with something hidden");
    for (int i = 0; i < 90; i++) { svg_open(NULL); draw_filters(600, 274, rtlOn); svg_close(); qt_tick(&S.filtX, 1 / 60.0f); } char n[20]; snprintf(n, sizeof n, "filters-%d", v); svg_open(path(n)); gfx_rect(0, 0, SB_W, SB_H, 0xff14121eu); draw_filters(600, 274, rtlOn); svg_close(); CHECK(!ncl && !noff, "pushed"); int a = -1; for (int i = 0; i < nbox; i++) if (box[i].what == 'a') a = i; CHECK(a >= 0 && box[a].x >= 599 && box[a].x + box[a].w <= 1301, "%s: the one focused is in sight (%.0f+%.0f)", LG[lg], a < 0 ? 0 : box[a].x, a < 0 ? 0 : box[a].w); } }
int main(int argc, char **argv) { dir = argc > 1 && argv[1][0] ? argv[1] : NULL; for (lg = 0; lg < NLG; lg++) for (rtlOn = 0; rtlOn < 2; rtlOn++) { const char *d = dir; if ((strcmp(LG[lg], "it") || rtlOn) && !(rtlOn && !lg)) dir = NULL; t_filters(); dir = d; } printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
