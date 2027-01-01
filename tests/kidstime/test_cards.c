/* tests/kidstime: the card a Kids profile finds when its time for today is over, in every language that has its words and
   right to left: what the remote does on it, and that its words stay inside. Given a folder, it writes it there */
#include "svg.h"
#include "words.h"
#include "core/kidstime.h"
#include "core/stremio.h"
#include <math.h>
#include <time.h>
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { if (++fails < 40) { printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } } while (0)
static int lg; const char *T(const char *k) { for (int i = 0; i < NKEYS; i++) if (!strcmp(KEYS[i], k)) return WORDS[lg][i]; CHECK(0, "no words for %s", k); return k; }
const char *T1(const char *en, const char *k, const char *v) { static char b[4][300]; static int q; q = (q + 1) & 3; char f[40]; snprintf(f, sizeof f, "{%s}", k); const char *t = T(en), *p = strstr(t, f); if (!p) { CHECK(0, "%s", t); return t; } snprintf(b[q], 300, "%.*s%s%s", (int)(p - t), t, v, p + strlen(f)); return b[q]; }
void gfx_shadow(float x, float y, float w, float h, float r, float b, uint32_t c) { (void)x; (void)y; (void)w; (void)h; (void)r; (void)b; (void)c; }
int text_wrap_count(const char *s, float mw, int max, int px, int wt, float tr) { int n = (int)ceilf(text_width(s, px, wt, tr) / mw * 1.06f); return n < 1 ? 1 : n > max ? max : n; }
static int cut; int text_draw_wrapped(const char *s, float x, float y, float mw, int max, int px, int wt, uint32_t c, float tr, int al, float lh) { int n = text_wrap_count(s, mw, max, px, wt, tr); if (text_width(s, px, wt, tr) > mw * max) cut++; if (al == ALIGN_START) al = rtlOn ? ALIGN_RIGHT : ALIGN_LEFT; const char *p = s;
  for (int i = 0; i < n; i++) { char b[400]; size_t k = 0, sp = 0; while (p[k] && k < 390) { b[k] = p[k]; b[k + 1] = 0; if (p[k] == ' ') sp = k; if (cw_of(b, px, wt) > mw && sp) { k = sp; break; } k++; } if (i == n - 1) { snprintf(b, sizeof b, "%s", p); k = strlen(p); } else b[k] = 0; text_draw(b, x, y + i * lh, px, wt, c, 0, mw, al); p += k; while (*p == ' ') p++; } return n; }
static char said[200]; void toast(const char *m, int ms, const char *k) { (void)ms; (void)k; snprintf(said, sizeof said, "%s", m); }
void sb_fmt_runtime(int m, char *o, size_t c) { if (m / 60) snprintf(o, c, m % 60 ? "%dh %dmin" : "%dh", m / 60, m % 60); else snprintf(o, c, "%dmin", m); }
/* the account */
static int locked = 1, given; static char lockOf[20]; static void (*then_)(void); const char *profiles_active(void) { return "p2"; } int profiles_locked(const char *id) { (void)id; return locked; } void whos_lock_then(const char *id, void (*f)(void)) { snprintf(lockOf, sizeof lockOf, "%s", id); then_ = f; } void kidstime_more(const char *id, time_t t, int m) { (void)t; given += !strcmp(id, "p2") ? m : 0; }
#include "ui/btnrow.c"
#include "screens/limitcard.c"
static const char *dir; static char path_[400]; static const char *path(const char *n) { snprintf(path_, sizeof path_, "%s/kidstime-%s-%s%s.svg", dir ? dir : "", n, LG[lg], rtlOn ? "-rtl" : ""); return dir ? path_ : NULL; }
static void inside(const char *what, float x0, float x1, float y0, float y1) { int nt = 0; CHECK(!noff && !ncl, "%s: what it pushed", what); CHECK(!cut, "%s %s: words cut", what, LG[lg]); cut = 0; for (int i = 0; i < nbox; i++) if (box[i].what == 't') { nt++; CHECK(box[i].x >= x0 - 1 && box[i].x + box[i].w <= x1 + 1 && box[i].y >= y0 && box[i].y + box[i].h <= y1, "%s %s%s: words out (%.0f+%.0f, %.0f+%.0f)", what, LG[lg], rtlOn ? " rtl" : "", box[i].x, box[i].w, box[i].y, box[i].h); } CHECK(nt > 1, "%s: nothing written", what); }
static void t_limit(void) {
  int to = K_LEFT; given = 0; locked = 1; then_ = NULL; limitcard_open(90); CHECK(app_overlay == &limitScreen, "over the page"); CHECK(L.b.sel == LB_OK && L.b.red[LB_MORE] && !L.b.red[LB_OK] && !strcmp(L.b.ic[0], "pf_lock"), "more time first and red, all right in focus"); for (int i = 0; i < 40; i++) limitScreen.tick(1 / 60.0f); svg_open(path("limit")); limitScreen.draw(); svg_close(); inside("limit", 300, 1620, 120, 960); CHECK(rtlOn ? L.b.x[LB_MORE] > L.b.x[LB_OK] : L.b.x[LB_MORE] < L.b.x[LB_OK], "more time where reading starts"); limitScreen.key(to); limitScreen.key(K_OK); CHECK(!app_overlay && then_ && !strcmp(lockOf, "main") && !given, "the code first"); then_(); CHECK(given == 30, "then half an hour");
  locked = 0; then_ = NULL; limitcard_open(30); limitScreen.key(to); said[0] = 0; limitScreen.key(K_OK); CHECK(!then_ && given == 30 && said[0], "no lock: no more time"); limitcard_open(30); limitScreen.key(K_OK); CHECK(!app_overlay, "all right"); limitcard_open(30); limitScreen.key(K_BACK); CHECK(!app_overlay, "Back"); for (int i = 0; i < 40; i++) limitScreen.tick(1 / 60.0f); nbox = 0; limitScreen.draw(); CHECK(!nbox, "gone"); }
int main(int argc, char **argv) { dir = argc > 1 && argv[1][0] ? argv[1] : NULL; for (lg = 0; lg < NLG; lg++) for (rtlOn = 0; rtlOn < 2; rtlOn++) { const char *d = dir; if (strcmp(LG[lg], "it") || rtlOn) { if (!(rtlOn && !lg)) dir = NULL; } t_limit(); dir = d; } printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
