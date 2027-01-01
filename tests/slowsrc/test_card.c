/* tests/slowsrc: the card that offers another source (src/screens/slowcard.c, src/ui/btnrow.c), in every language that has
   its words and right to left: what the remote does, and that its words stay inside. Given a folder, it writes it there */
#include "svg.h"
#include "words.h"
#include <math.h>
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { if (++fails < 40) { printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } } while (0)
static int lg; const char *T(const char *k) { for (int i = 0; i < NKEYS; i++) if (!strcmp(KEYS[i], k)) return WORDS[lg][i]; CHECK(0, "no words for %s", k); return k; }
void gfx_shadow(float x, float y, float w, float h, float r, float b, uint32_t c) { (void)x; (void)y; (void)w; (void)h; (void)r; (void)b; (void)c; }
void gfx_rrect_v(float x, float y, float w, float h, float r, uint32_t a, uint32_t b) { (void)b; gfx_rrect(x, y, w, h, r, a); }
int text_wrap_count(const char *s, float mw, int max, int px, int wt, float tr) { int n = (int)ceilf(text_width(s, px, wt, tr) / mw * 1.06f); return n < 1 ? 1 : n > max ? max : n; }
int text_draw_wrapped(const char *s, float x, float y, float mw, int max, int px, int wt, uint32_t c, float tr, int al, float lh) { int n = text_wrap_count(s, mw, max, px, wt, tr); if (al == ALIGN_START) al = rtlOn ? ALIGN_RIGHT : ALIGN_LEFT; const char *p = s;
  for (int i = 0; i < n; i++) { char b[400]; size_t k = 0, sp = 0; while (p[k] && k < 390) { b[k] = p[k]; b[k + 1] = 0; if (p[k] == ' ') sp = k; if (cw_of(b, px, wt) > mw && sp) { k = sp; break; } k++; } if (i == n - 1) { snprintf(b, sizeof b, "%s", p); k = strlen(p); } else b[k] = 0; text_draw(b, x, y + i * lh, px, wt, c, 0, mw, al); p += k; while (*p == ' ') p++; } return n; }
#define GAP BGAP
#define pick bpick
#include "ui/btnrow.c"
#undef GAP
#undef pick
#include "screens/slowcard.c"
static const char *dir; static char path_[400]; static const char *path(int want) { snprintf(path_, sizeof path_, "%s/slow-%s%s.svg", dir ? dir : "", LG[lg], rtlOn ? "-rtl" : ""); return dir && want ? path_ : NULL; }
static int nt; static void inside(const char *what, float x0, float x1) { nt = 0; CHECK(!noff && !ncl, "%s: what it pushed", what); for (int i = 0; i < nbox; i++) if (box[i].what == 't') { nt++; CHECK(box[i].x >= x0 - 1 && box[i].x + box[i].w <= x1 + 1 && box[i].y >= 0 && box[i].y + box[i].h <= SB_H + 4, "%s %s%s: words out (%.0f+%.0f, %.0f)", what, LG[lg], rtlOn ? " rtl" : "", box[i].x, box[i].w, box[i].y); } CHECK(nt > 0, "%s: words", what); }
static void t_slow(void) {
  slowcard_open("4K \xc2\xb7 HDR10 \xc2\xb7 Dolby Atmos", "18.4 GB \xc2\xb7 Torrentio", 100); CHECK(slowcard_key(K_OK, 100.3) == SLOWCARD_NONE, "an OK meant for the film"); CHECK(slowcard_key(K_OK, 102) == SLOWCARD_YES && slowcard_key(K_BACK, 102) == SLOWCARD_NO, "yes, no"); slowcard_key(K_RIGHT, 102); CHECK(slowcard_key(K_OK, 102) == SLOWCARD_NO, "stay"); slowcard_key(K_LEFT, 102); CHECK(slowcard_tick(0.01f, 110) == SLOWCARD_NONE && slowcard_tick(0.01f, 126) == SLOWCARD_LATER, "nobody: it goes away");
  for (int i = 0; i < 60; i++) slowcard_tick(1 / 60.0f, 104); svg_open(path(!rtlOn || !lg)); slowcard_draw(); svg_close(); inside("slow", 40, 1880); slowcard_close(); for (int i = 0; i < 60; i++) slowcard_tick(1 / 60.0f, 104); nbox = 0; slowcard_draw(); CHECK(!nbox && slowcard_tick(0.1f, 900) == SLOWCARD_NONE, "gone"); }
int main(int argc, char **argv) { dir = argc > 1 ? argv[1] : NULL; for (lg = 0; lg < NLG; lg++) for (rtlOn = 0; rtlOn < 2; rtlOn++) t_slow(); printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
