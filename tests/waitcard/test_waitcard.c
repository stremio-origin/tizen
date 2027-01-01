/* tests/waitcard: src/screens/waitcard.c as it is, the app around it made up */
#include "screens/waitcard.c"
#include "words.h"
#include <math.h>
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
/* the words: wider than they are, and where they go */
static int lg, rtl; static float X0, X1, Y0, Y1, offX; static int nt;
const char *T(const char *k) { for (int i = 0; i < NKEYS; i++) if (!strcmp(KEYS[i], k)) return WORDS[lg][i]; CHECK(0, "no words for %s", k); return k; }
float text_width(const char *s, int px, int wt, float tr) { int n = 0; for (; *s; s++) n += (*s & 0xc0) != 0x80; return n * px * 0.56f; }
int text_line_height(int px) { return px * 6 / 5; }
static void at(float x, float w, float y, float h, const char *s) { nt++; CHECK(x >= X0 && x + w <= X1 && y >= Y0 && y + h <= Y1, "%s%s: outside (%.0f+%.0f): %s", LG[lg], rtl ? " rtl" : "", x, w, s); }
float text_draw(const char *s, float x, float y, int px, int wt, uint32_t c, float tr, float mw, int al) { float w = text_width(s, px, wt, tr); if (mw > 0) { CHECK(w <= mw, "%s: cut: %s", LG[lg], s); } at(al == ALIGN_RIGHT ? x - w : x, w, y, text_line_height(px), s); return w; }
int text_wrap_count(const char *s, float mw, int max, int px, int wt, float tr) { int n = (int)ceilf(text_width(s, px, wt, tr) / mw * 1.08f); return n < 1 ? 1 : n > max ? max : n; }
static float wrapEnd; int text_draw_wrapped(const char *s, float x, float y, float mw, int max, int px, int wt, uint32_t c, float tr, int al, float lh) { int n = text_wrap_count(s, mw, max, px, wt, tr); CHECK(text_width(s, px, wt, tr) * 1.05f <= mw * max, "%s: cut: %s", LG[lg], s); at(rtl ? x - mw : x, mw, y, n * lh, s); wrapEnd = y + n * lh; return n; }
/* the drawing */
uint32_t ACC, ACC2, ACC3, ACC_D, ACC_FG; static float btnY = 1e9f; static int posters;
void gfx_rect(float x, float y, float w, float h, uint32_t c) {} void gfx_rrect(float x, float y, float w, float h, float r, uint32_t c) {} void gfx_ring(float x, float y, float w, float h, float r, float t, uint32_t c) {} void gfx_shadow(float x, float y, float w, float h, float r, float b, uint32_t c) {}
static int pushed; void gfx_opacity_push(float k) { pushed++; } void gfx_opacity_pop(void) { pushed--; } void gfx_offset_push(float x, float y) { pushed++; } void gfx_offset_pop(void) { pushed--; }
void lglass_accent(float x, float y, float w, float h, float r, float a) {} void icon_draw(const char *n, float x, float y, float s, uint32_t c) {}
const char *sb_poster_of(const Item *it, char *b, size_t n) { snprintf(b, n, "%s", it->poster); return b; } GLuint img_get_shaped(const char *u, int w, int h, float r, int f) { return 7; } int img_shaped_failed(const char *u, int w, int h, float r, int f) { return 0; } int ph_picture(GLuint t, float x, float y, float w, float h, float r, uint32_t c) { posters += t == 7; return 1; }
static int nhit, shield; static Hit hits[8]; void hit_shield(float x, float y, float w, float h) { shield++; } void hit_add(float x, float y, float w, float h, HitFn f, HitFn a, int i, int b) { hits[nhit++ & 7] = (Hit){ x, y, w, h, f, a, i, b }; btnY = y; }

static int nudged; void nudge_start(Nudge *n, int k) { nudged++; } void nudge_tick(Nudge *n, float dt) {} float nudge_x(const Nudge *n) { return 0; } float nudge_y(const Nudge *n) { return 0; } void sound_focus(void) {}
/* the app */
Scr SCR = SCR_HOME; Screen *app_overlay; int app_splash_done = 1; static double now_ = 100; double app_now(void) { return now_; } static float idle = 20; float app_idle(void) { return idle; } int app_rtl(void) { return rtl; }
static int playing, whos, welc, saver, arr; int player_open(void) { return playing; } int whos_is_open(void) { return whos; } int welcome_is_open(void) { return welc; } int saver_on(void) { return saver; } int homeedit_on(void) { return arr; }
static const char *who = "p1"; const char *profiles_active(void) { return who; }
static char did[200]; void app_go(Scr s, const void *p, int ns) { const DetailParams *d = p; snprintf(did + strlen(did), sizeof did - strlen(did), "page %d %s %d%d%d;", s == SCR_DETAIL, d->it.id, d->openStreams, d->playNow, ns); SCR = s; }
void player_choose_best(const char *t, const char *id, const char *v) { snprintf(did + strlen(did), sizeof did - strlen(did), "play %s %s %s;", t, id, v); playing = 1; }

static void look(void) { for (int i = 0; i < 40; i++) waitScreen.tick(1 / 60.0f); nhit = shield = nt = posters = 0; X0 = 370; X1 = 1550; Y0 = 266; Y1 = 814; waitScreen.draw(); CHECK(nhit == 2 && shield == 1 && posters == 1 && !pushed && nt >= 6, "%s: what is on it", LG[lg]); CHECK(wrapEnd <= btnY, "%s: words over the buttons (%.0f, %.0f)", LG[lg], wrapEnd, btnY); }
int main(void) {
  Item f; memset(&f, 0, sizeof f); snprintf(f.id, sizeof f.id, "tt8"); snprintf(f.type, sizeof f.type, "movie"); snprintf(f.name, sizeof f.name, "A film with a name so long it takes two lines"); snprintf(f.metaLine, sizeof f.metaLine, "2026"); snprintf(f.poster, sizeof f.poster, "http://x/p.jpg");
  /* when it comes */
  CHECK(!waitcard_busy(), "nothing"); waitcard_tick(); CHECK(!app_overlay, "nothing asked"); waitcard_ask(&f); CHECK(waitcard_busy() && !app_overlay, "asked");
  Screen other; int *flag[] = { &playing, &whos, &welc, &saver, &arr }; for (int i = 0; i < 5; i++) { *flag[i] = 1; waitcard_tick(); CHECK(!app_overlay, "not over that (%d)", i); *flag[i] = 0; }
  SCR = SCR_LOGIN; waitcard_tick(); CHECK(!app_overlay, "signing in"); SCR = SCR_SEARCH; waitcard_tick(); CHECK(!app_overlay, "writing"); SCR = SCR_HOME; app_overlay = &other; waitcard_tick(); CHECK(app_overlay == &other, "another card"); app_overlay = NULL;
  idle = 0.3f; waitcard_tick(); CHECK(!app_overlay, "keys being pressed"); idle = 3; waitcard_tick(); CHECK(app_overlay == &waitScreen && waitcard_busy(), "now");
  /* Later, Back: nothing else happens */
  waitScreen.key(K_OK); CHECK(app_overlay && !did[0], "an OK meant for the page"); now_ += 1; waitScreen.key(K_LEFT); CHECK(nudged == 1 && !W.sel, "the first"); waitScreen.key(K_RIGHT); CHECK(W.sel == B_LATER, "across"); waitScreen.key(K_RIGHT); CHECK(nudged == 2, "the last"); waitScreen.key(K_OK);
  CHECK(!app_overlay && !did[0] && SCR == SCR_HOME && !waitcard_busy(), "Later"); waitcard_tick(); CHECK(!app_overlay, "once"); waitcard_open(&f); waitScreen.key(K_BACK); CHECK(!app_overlay && !did[0], "Back"); CHECK(waitScreen.key(K_OK) == -1, "closed: the key is the page's");
  /* Watch now: its page, and it plays over it */
  waitcard_open(&f); now_ += 1; waitScreen.key(K_OK); CHECK(!app_overlay && !strcmp(did, "page 1 tt8 000;play movie tt8 tt8;"), "%s", did); playing = 0;
  waitcard_ask(&f); who = "p2"; waitcard_tick(); CHECK(!app_overlay && !waitcard_busy(), "another person's"); who = "p1";
  for (lg = 0; lg < NLG; lg++) for (rtl = 0; rtl < 2; rtl++) { waitcard_open(&f); look(); hits[1].focus(hits[1].a, 0); CHECK(W.sel == B_LATER, "the pointer"); }
  waitScreen.key(K_BACK); for (int i = 0; i < 40; i++) waitScreen.tick(1 / 60.0f); nt = 0; waitScreen.draw(); CHECK(!nt, "gone");
  printf("waitcard: %d checks, %d failed\n", checks, fails); return fails != 0; }
