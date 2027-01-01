/* tests/linestep: the card of "Line by line" in every language that has its words and right to left: that the words stay inside.
   Given a folder, it writes it there */
#include "svg.h"
#include "words.h"
#include <math.h>
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { if (++fails < 40) { printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } } while (0)
static int lg; const char *T(const char *k) { for (int i = 0; i < NKEYS; i++) if (!strcmp(KEYS[i], k)) return WORDS[lg][i]; CHECK(0, "no words for %s", k); return k; }
void gfx_shadow(float x, float y, float w, float h, float r, float b, uint32_t c) { (void)x; (void)y; (void)w; (void)h; (void)r; (void)b; (void)c; }
int text_wrap_count(const char *s, float mw, int max, int px, int wt, float tr) { float w = text_width(s, px, wt, tr); int n = (int)ceilf(w * 1.06f / mw); return n < 1 ? 1 : n > max ? max : n; }
/* as the app draws it: x is the anchor, the centre of centred words (taken for the left edge here once, it hid words drawn outside the card) */
static int cut; int text_draw_wrapped(const char *s, float x, float y, float mw, int max, int px, int wt, uint32_t c, float tr, int al, float lh) { int n = text_wrap_count(s, mw, max, px, wt, tr); if (text_width(s, px, wt, tr) > mw * max) cut++; if (al == ALIGN_START) al = rtlOn ? ALIGN_RIGHT : ALIGN_LEFT; const char *p = s;
  for (int i = 0; i < n; i++) { char b[400]; size_t k = 0, sp = 0; while (p[k] && k < 390) { b[k] = p[k]; b[k + 1] = 0; if (p[k] == ' ') sp = k; if (cw_of(b, px, wt) > mw && sp) { k = sp; break; } k++; } if (i == n - 1) { snprintf(b, sizeof b, "%s", p); k = strlen(p); } else b[k] = 0; text_draw(b, x, y + i * lh, px, wt, c, 0, mw, al); p += k; while (*p == ' ') p++; } return n; }
#include "screens/linecard.c"
static const char *dir; static char path_[400]; static const char *path(const char *n) { snprintf(path_, sizeof path_, "%s/%s-%s%s.svg", dir ? dir : "", n, LG[lg], rtlOn ? "-rtl" : ""); return dir ? path_ : NULL; }
static void show(const char *n) { for (int i = 0; i < 60; i++) linecard_tick(1 / 60.0f); svg_open(path(n)); gfx_rect(0, 0, SB_W, SB_H, 0xff303840u); linecard_draw(); svg_close(); CHECK(!noff, "%s: what it pushed", n); int nt = 0;
  for (int i = 0; i < nbox; i++) if (box[i].what == 't') { nt++; CHECK(box[i].x >= SB_W / 2 - LW / 2 - 1 && box[i].x + box[i].w <= SB_W / 2 + LW / 2 + 1 && box[i].y >= C.y && box[i].y + box[i].h <= C.y + C.h + 1, "%s %s%s: words outside: %.0f %.0f %.0f", n, LG[lg], rtlOn ? " rtl" : "", box[i].x, box[i].w, box[i].y); for (int j = i + 1; j < nbox; j++) if (box[j].what == 't' && fabsf(box[i].y - box[j].y) < 12) CHECK(box[i].x + box[i].w <= box[j].x + 1 || box[j].x + box[j].w <= box[i].x + 1, "%s %s%s: one over the other", n, LG[lg], rtlOn ? " rtl" : ""); } CHECK(nt >= 4, "%s: %d words", n, nt); }
static void t_line(void) {
  linecard_open(); CHECK(linecard_on(), "up"); show("wait"); linecard_show(LINECARD_NO, "", -1, 0); show("none"); linecard_show(LINECARD_READY, "Non \xc3\xa8 come sembra, te lo giuro.", 123, 1204); show("line"); linecard_show(LINECARD_READY, "Se mi avessi ascoltato quando ti ho detto di non aprire quella porta, adesso non saremmo qui a parlarne con la polizia che ci aspetta in fondo alle scale.", 1203, 1204); show("long"); linecard_show(LINECARD_READY, "", -1, 1204); show("before");
  CHECK(linecard_ptr(SB_W / 2 - 300, C.y + 20, 1) == (rtlOn ? 1 : -1) && linecard_ptr(SB_W / 2 + 300, C.y + 20, 1) == (rtlOn ? -1 : 1) && !linecard_ptr(SB_W / 2 + 300, C.y + 20, 0) && !linecard_ptr(10, 900, 1), "its sides"); linecard_end(K_LEFT); linecard_close(); CHECK(!linecard_on() && !linecard_ptr(SB_W / 2, C.y + 20, 1), "away"); for (int i = 0; i < 60; i++) linecard_tick(1 / 60.0f); svg_open(NULL); linecard_draw(); svg_close(); CHECK(!nbox, "nothing left"); }
int main(int argc, char **argv) { dir = argc > 1 && argv[1][0] ? argv[1] : NULL; for (lg = 0; lg < NLG; lg++) for (rtlOn = 0; rtlOn < 2; rtlOn++) { const char *d = dir; if (strcmp(LG[lg], "it") || rtlOn) if (!(rtlOn && !lg)) dir = NULL; t_line(); dir = d; } printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
