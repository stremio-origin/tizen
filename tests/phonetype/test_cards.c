/* tests/phonetype: typing from the phone beside a letter board (src/ui/phonetype.c), with the phone played by the test: what
   arrives, what is left out, and that the code and its words stay inside, in every language and right to left. Given a
   folder, it is written there as SVG */
#include "svg.h"
#include "words.h"
#include <math.h>
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { if (++fails < 40) { printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } } while (0)
static int lg; const char *T(const char *k) { for (int i = 0; i < NKEYS; i++) if (!strcmp(KEYS[i], k)) return WORDS[lg][i]; CHECK(0, "no words for %s", k); return k; }
int text_wrap_count(const char *s, float mw, int max, int px, int wt, float tr) { int n = (int)ceilf(text_width(s, px, wt, tr) / mw * 1.06f); return n < 1 ? 1 : n > max ? max : n; }
int text_draw_wrapped(const char *s, float x, float y, float mw, int max, int px, int wt, uint32_t c, float tr, int al, float lh) { int n = text_wrap_count(s, mw, max, px, wt, tr); if (al == ALIGN_START) al = rtlOn ? ALIGN_RIGHT : ALIGN_LEFT; const char *p = s;
  for (int i = 0; i < n; i++) { char b[400]; size_t k = 0, sp = 0; while (p[k] && k < 390) { b[k] = p[k]; b[k + 1] = 0; if (p[k] == ' ') sp = k; if (cw_of(b, px, wt) > mw && sp) { k = sp; break; } k++; } if (i == n - 1) { snprintf(b, sizeof b, "%s", p); k = strlen(p); } else b[k] = 0; text_draw(b, x, y + i * lh, px, wt, c, 0, mw, al); p += k; while (*p == ' ') p++; } return n; }
#include "phone.h"
static const char *dir; static char path_[400]; static const char *path(const char *n) { snprintf(path_, sizeof path_, "%s/phonetype-%s-%s%s.svg", dir ? dir : "", n, LG[lg], rtlOn ? "-rtl" : ""); return dir ? path_ : NULL; }
static int next(PhoneType *p, char *o, size_t cap) { nowT += 1; return phonetype_tick(p, o, cap); }
static void t_type(void) {
  PhoneType p; char b[61] = "", s[8]; phone_types("before"); phonetype_open(&p); phonePlain = 0; CHECK(!next(&p, b, sizeof b) && p.ok && p.url[0] && phonePlain == 1, "the code is there, the page told what it is for"); CHECK(!next(&p, b, sizeof b) && !b[0], "what was typed before stays out");
  phone_types("Anna"); CHECK(next(&p, b, sizeof b) && !strcmp(b, "Anna"), "typed: %s", b); CHECK(!next(&p, b, sizeof b), "once"); phone_types("Anna B"); CHECK(!phonetype_tick(&p, b, sizeof b), "looked at twice a second"); CHECK(next(&p, b, sizeof b) && !strcmp(b, "Anna B"), "the whole text: %s", b);
  static const char *const LINK[] = { "https://example.com/x", "http://example.com", " magnet:?xt=1" }; for (int i = 0; i < 3; i++) { phone_types(LINK[i]); CHECK(!next(&p, b, sizeof b) && !strcmp(b, "Anna B"), "a link is not words: %s", LINK[i]); }
  phone_types(""); CHECK(next(&p, b, sizeof b) && !b[0], "emptied"); phone_types("per\xc3\xb2 \xc3\xa8"); CHECK(next(&p, s, sizeof s) && !strcmp(s, "per\xc3\xb2 "), "cut between letters: %s", s); }
static void t_draw(void) { /* beside the letters of a profile's name (src/screens/whos.c) */
  PhoneType p; char b[61]; phonetype_open(&p); float kw = 832, w = (SB_W - kw) / 2 - 48 - 40, x = rtlOn ? 40 : SB_W / 2 + kw / 2 + 48, y = SB_H - 50 - PHONETYPE_H; nbox = 0; phonetype_draw(&p, x, y, w); CHECK(!nbox, "no address yet: nothing"); next(&p, b, sizeof b);
  svg_open(path("name")); phonetype_draw(&p, x, y, w); svg_close(); int nt = 0, ni = 0; CHECK(!noff && !ncl, "what it pushed");
  for (int i = 0; i < nbox; i++) { nt += box[i].what == 't'; ni += box[i].what == 'i'; CHECK(box[i].x >= x - 1 && box[i].x + box[i].w <= x + w + 1 && box[i].y >= y - 1 && box[i].y + box[i].h <= y + PHONETYPE_H + 1, "%s%s: outside: %.0f %.0f %.0f %.0f", LG[lg], rtlOn ? " rtl" : "", box[i].x, box[i].y, box[i].w, box[i].h); } CHECK(ni == 1 && nt >= 2, "the code and its words"); }
int main(int argc, char **argv) { dir = argc > 1 && *argv[1] ? argv[1] : NULL; t_type(); for (lg = 0; lg < NLG; lg++) for (rtlOn = 0; rtlOn < 2; rtlOn++) { const char *d = dir; if (strcmp(LG[lg], "it") && !(rtlOn && !lg)) dir = NULL; t_draw(); dir = d; } printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
