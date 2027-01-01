/* tests/sub2: subtitles in a second language (src/screens/sub2.c and the player's part of it) */
#include "screens/sub2.c"
#include <math.h>
#include <stdlib.h>
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
/* the file: two lines on track 2, one of them a sign placed by the file, one at the top; track 3 nothing */
static double askedT; static int askedN;
int mkv_lines_at(MkvSession *s, int n, double t, MkvLine *o, int max, char *b, int cap) { (void)s; (void)max; (void)b; (void)cap; askedT = t; askedN = n; if (n != 2 || t < 10 || t > 12) return 0; memset(o, 0, 4 * sizeof *o);
  for (int i = 0; i < 4; i++) { o[i].x = o[i].y = -1; } o[0].t = "SIGN"; o[0].x = 20; o[0].y = 30; o[1].t = "TOP"; o[1].an = 8; o[2].t = "Hello\n  there "; o[2].an = 2; o[3].t = "Second"; return 4; }
/* downloads: answered when the test says */
static void (*cb)(int, Cue *, int, void *); static void *cbUd; static int loads, freed; static char lastUrl[200];
void subs_load_lang(const char *u, const char *l, void (*f)(int, Cue *, int, void *), void *ud) { (void)l; cb = f; cbUd = ud; loads++; snprintf(lastUrl, sizeof lastUrl, "%s", u); }
void subs_free(Cue *c, int n) { if (!c) return; for (int i = 0; i < n; i++) free(c[i].t); free(c); freed++; }
static Cue *cues(void) { Cue *c = calloc(2, sizeof *c); c[0].s = 5; c[0].e = 7; c[0].t = strdup("Uno\r\nDue"); c[1].s = 6; c[1].e = 8; c[1].t = strdup("Tre"); return c; }
const char *subs_lang_canon(const char *c, char *o, size_t n) { snprintf(o, n, "%.2s", c); return o; } int subs_lang_match(const char *a, const char *b) { return *a && *b && !strncmp(a, b, 2); }
/* the player around it */
#define lang_match subs_lang_match
#define SB_W 1920
#define SB_H 1080
typedef struct { int k, ls, i, on, spin; char lb[200], u[1024]; } TItem; typedef struct { TItem *items; int n; char title[64]; } TCol; typedef struct { float v, to; } Mo;
typedef struct { int idx, forced; char lang[16]; } Emb;
static struct { int isTrailer, embKnown, nEmb, mkvTracksOk, nExt, nAdx, extLoading, adxLoading, s2Done, live, mode; double subDelay; char curSub[300]; Emb emb[8]; SubEntry *ext, *adx; struct { char lang[24]; } pick; Mo s2Y, subB, posA; } P; static int posPct = 8; static int pos_pct(void) { return posPct; }
static unsigned char embKind[16]; static MkvSession *mkv = (MkvSession *)&P; static double nowV; static double video_time(void) { return nowV; }
static TItem *col_add(TCol *c, int k) { c->items = realloc(c->items, (size_t)(c->n + 1) * sizeof *c->items); TItem *x = &c->items[c->n++]; memset(x, 0, sizeof *x); x->k = k; return x; }
const char *T(const char *s) { return s; } static void emb_label(int i, char *o, size_t n) { snprintf(o, n, "%s", P.emb[i].lang); }
static int toasts, shown; void toast(const char *s, int ms, void *x) { (void)s; (void)ms; (void)x; toasts++; } static void refresh_tray(int k) { (void)k; }
static char kept[30]; const char *store_get(const char *k, const char *d) { (void)k; return kept[0] ? kept : d; } void store_set(const char *k, const char *v) { (void)k; snprintf(kept, sizeof kept, "%s", v); }
typedef struct { int px; unsigned col, ol; float bo; } SubStyle; static const SubStyle *sub_style(void) { static SubStyle s = { 38, 1, 2, 0 }; return &s; } static int subw(void) { return 600; } float text_width(const char *s, int p, int w, float t) { (void)w; (void)t; return (float)strlen(s) * p / 2; }
static char drew[300]; static float drewY; static int drewPx; static void sub_lines_draw(char **lp, int n, float mw, float y, int px, unsigned c, unsigned o, float b) { (void)mw; (void)c; (void)o; (void)b; drew[0] = 0; for (int i = 0; i < n; i++) { strcat(drew, lp[i]); strcat(drew, "|"); } drewY = y; drewPx = px; }
#define SUB_BOX 400
static float subUp = -1, subBox[SUB_BOX][4]; static int nSubBox, scope = 1; static int player_sub_scope(void) { return scope; } static double clk = 100; static double now_(void) { return clk; } static const float C_EASE[4];
static float moved; static void mo_set(Mo *m, float v) { m->v = m->to = v; moved = 0; } static void mo_to(Mo *m, float v, float dur, const float *c, float d) { (void)c; (void)d; if (m->to != v) moved = dur; m->v = m->to = v; } /* (arrived at once; moved: how long it would take) */
#include "player_part.h"
static const char *draw(double t) { drew[0] = 0; nowV = t; draw_sub2(); return drew; }
#define DRAW(t, want) do { const char *g = draw(t); CHECK(!strcmp(g, want), "at %.1f \"%s\", not \"%s\"", (double)(t), g, want); } while (0)
static const char *col(const TCol *c) { static char b[600]; b[0] = 0; for (int i = 0; i < c->n; i++) { strcat(b, c->items[i].k == 4 ? c->items[i].lb : c->items[i].k ? "~" : "-"); if (c->items[i].on) strcat(b, "*"); if (c->items[i].spin) strcat(b, "?"); strcat(b, " "); } return b; }
static TCol A, B; static void tab(const char *a, const char *b, int line) { free(A.items); free(B.items); memset(&A, 0, sizeof A); memset(&B, 0, sizeof B); sub2_tab(&A, &B); char x[600]; snprintf(x, sizeof x, "%s", col(&A)); CHECK(!strcmp(x, a) && !strcmp(col(&B), b), "(line %d) \"%s\" / \"%s\"", line, x, col(&B)); }
#define TAB(a, b) tab(a, b, __LINE__)
static TItem *row(TCol *c, const char *lb) { for (int i = 0; i < c->n; i++) if (!strcmp(c->items[i].lb, lb)) return &c->items[i]; printf("no row %s\n", lb); exit(1); }
static void entry(SubEntry *e, const char *lang, const char *name, const char *url) { snprintf(e->lang, sizeof e->lang, "%s", lang); snprintf(e->name, sizeof e->name, "%s", name); snprintf(e->url, sizeof e->url, "%s", url); }
static void film(void) { sub2_reset(); P.s2Done = 0; snprintf(P.curSub, sizeof P.curSub, "off"); P.pick.lang[0] = 0; }
int main(void) {
  static SubEntry ex[3], ad[4]; P.live = 1; P.subB.v = P.subB.to = 86.4f; DRAW(11, "");
  /* before anything is known, then the lists: no picture tracks, one a language of the downloaded ones */
  P.extLoading = 1; TAB("Off* ~ ~ ", "~ ~ "); P.extLoading = 0; P.embKnown = 1; TAB("Off* - ", "- ");
  const char *L[] = { "ita", "ita", "eng", "jpn" }; P.nEmb = 4; P.mkvTracksOk = 1; for (int i = 0; i < 4; i++) { P.emb[i].idx = i; snprintf(P.emb[i].lang, 16, "%s", L[i]); embKind[i] = 1; } embKind[3] = 3; P.emb[0].forced = 1;
  entry(&ex[0], "it", "Italian", "u1"); entry(&ex[1], "en", "English", "u2"); entry(&ex[2], "en", "English", "u3"); entry(&ad[0], "en", "English", "a1"); entry(&ad[1], "fr", "French", "a2"); entry(&ad[2], "fr", "French", "a3"); P.ext = ex; P.nExt = 3; P.adx = ad; P.nAdx = 3;
  TAB("Off* ita ita eng ", "Italian English French ");
  /* the file's own: the dialogue only, a little smaller, above a line's room, on the file's clock */
  snprintf(P.curSub, sizeof P.curSub, "emb:1"); sub2_choose(row(&A, "eng")); CHECK(sub2_is_emb(2) && !strcmp(kept, "en"), "the file's English: %d, kept %s", sub2_is_emb(2), kept); TAB("Off ita ita eng* ", "Italian English French ");
  DRAW(11, "Hello|there |Second|"); CHECK(fabsf(drewY - 808.65f) < .1f && drewPx == 33, "at %.0f, %d px", drewY, drewPx); DRAW(9, ""); P.subDelay = 2; DRAW(13, "Hello|there |Second|"); CHECK(askedT == 11, "the delay is the file's: both its tracks"); snprintf(P.curSub, sizeof P.curSub, "ext:u1"); draw(11); CHECK(askedT == 11, "the delay is the downloaded one's"); P.subDelay = 0;
  P.mkvTracksOk = 0; DRAW(11, ""); P.mkvTracksOk = 1; P.mode = 7; DRAW(11, ""); P.mode = 0;
  /* right above the usual lines: three lines of 44.55 over theirs, which stand on 993.6 and are 51.3 each */
#define AT(up, foot) do { DRAW(11, "Hello|there |Second|"); float w = (foot) - (float)(up) - 133.65f; CHECK(fabsf(drewY - w) < .1f, "at %.1f, not %.1f", drewY, w); } while (0)
  clk += 1; snprintf(P.curSub, sizeof P.curSub, "emb:1"); DRAW(9, ""); subUp = 51.3f; AT(51.3, 993.6f); subUp = 102.6f; AT(102.6, 993.6f); CHECK(moved > .1f, "a second line comes: it makes room gliding"); subUp = 51.3f; AT(102.6, 993.6f); subUp = -1; AT(102.6, 993.6f); /* (theirs shorter, or gone first: still) */
  DRAW(9, ""); subUp = 51.3f; AT(51.3, 993.6f); CHECK(!moved, "a new line: there at once");
  P.subB.v = P.subB.to = 420; AT(51.3, 660); clk += 1; AT(51.3, 660); P.subB.v = P.subB.to = 86.4f; AT(51.3, 993.6f); clk += 1; /* the controls come and go */
  /* styled and picture ones: over the block at the bottom, whatever signs there are */
#define BOX(...) do { const float b_[4] = { __VA_ARGS__ }; memcpy(subBox[nSubBox++], b_, sizeof b_); } while (0)
  subUp = -1; DRAW(9, ""); BOX(700, 950, 500, 60); BOX(100, 800, 200, 60); BOX(800, 500, 300, 80); BOX(0, 300, 1920, 780); AT(49.6, 993.6f); BOX(700, 885, 500, 60); AT(114.6, 993.6f); nSubBox = 0; AT(114.6, 993.6f);
  DRAW(9, ""); BOX(700, 606, 500, 60); BOX(800, 1000, 300, 60); P.subB.v = P.subB.to = 420; AT(60, 660); nSubBox = 0; P.subB.v = P.subB.to = 86.4f; clk += 1;
  DRAW(9, ""); BOX(800, 60, 300, 60); AT(60, 993.6f); nSubBox = 0; /* a sign at the top only: where it was */
  DRAW(9, ""); scope = 2; AT(102.6, 993.6f); scope = 1; DRAW(9, ""); P.posA.v = 1; subUp = 0; AT(51.3, 993.6f); P.posA.v = 0; subUp = -1; /* drawn by the TV; the position being set */
  DRAW(9, ""); snprintf(P.curSub, sizeof P.curSub, "off"); AT(0, 993.6f); snprintf(P.curSub, sizeof P.curSub, "ext:u1");
  /* a downloaded one */
  sub2_choose(row(&B, "French")); CHECK(!strcmp(lastUrl, "a2") && loads == 1 && sub2_loading(), "asked %s", lastUrl); TAB("Off ita ita eng ", "Italian English French*? "); cb(200, cues(), 2, cbUd); TAB("Off ita ita eng ", "Italian English French* ");
  DRAW(5.5, "Uno|Due|"); DRAW(6.5, "Uno|Due|Tre|"); DRAW(7.5, "Tre|"); DRAW(8.5, ""); CHECK(!strcmp(kept, "fr"), "kept %s", kept); P.subDelay = 1; DRAW(5.5, ""); snprintf(P.curSub, sizeof P.curSub, "emb:1"); DRAW(5.5, "Uno|Due|"); P.subDelay = 0;
  /* one that is not its language's first is the one listed while on */
  { TItem x = { 4, 2, 2, 0, 0, "", "2:ext" }; sub2_choose(&x); } TAB("Off ita ita eng ", "Italian English French*? "); CHECK(row(&B, "French")->i == 2, "the one on");
  /* a late answer to a choice changed since; an answer that never comes, once more, then off and said */
  void *old = cbUd; void (*f)(int, Cue *, int, void *) = cb; sub2_choose(row(&B, "English")); int fr = freed; f(200, cues(), 2, old); CHECK(freed == fr + 1 && sub2_loading(), "a late answer dropped"); int l0 = loads; cb(0, NULL, 0, cbUd); CHECK(loads == l0 + 1 && !toasts, "asked again"); cb(0, NULL, 0, cbUd); CHECK(!sub2_kind() && toasts == 1, "off, and said"); sub2_choose(row(&B, "English")); cb(404, NULL, 0, cbUd); CHECK(!sub2_kind() && toasts == 2 && !strcmp(kept, "en"), "a file that isn't there");
  /* another film: the language kept, once its usual subtitles are on; the file's own first, never the forced one; not twice the same */
  film(); sub2_auto(); CHECK(!sub2_kind() && !P.s2Done, "nothing with the subtitles off"); snprintf(P.curSub, sizeof P.curSub, "emb:1"); P.embKnown = 0; sub2_auto(); CHECK(!sub2_kind(), "the file not read yet"); P.embKnown = 1; sub2_auto(); CHECK(sub2_is_emb(2) && P.s2Done, "English beside Italian");
  film(); snprintf(P.curSub, sizeof P.curSub, "emb:2"); sub2_auto(); CHECK(!sub2_kind(), "English already"); snprintf(kept, sizeof kept, "it"); film(); snprintf(P.curSub, sizeof P.curSub, "emb:2"); sub2_auto(); CHECK(sub2_is_emb(1), "not the forced one"); snprintf(kept, sizeof kept, "fr"); film(); snprintf(P.curSub, sizeof P.curSub, "emb:1"); l0 = loads; sub2_auto(); CHECK(sub2_is_url("a2") && loads == l0 + 1, "a downloaded one"); cb(0, NULL, 0, cbUd); cb(0, NULL, 0, cbUd); CHECK(!sub2_kind() && toasts == 2, "chosen by the app: nothing said"); sub2_auto(); CHECK(loads == l0 + 2, "not tried for ever");
  film(); snprintf(kept, sizeof kept, "ja"); snprintf(P.curSub, sizeof P.curSub, "emb:1"); sub2_auto(); CHECK(!sub2_kind() && !P.s2Done, "none in Japanese but pictures: still looked for");
  { TItem x = { 4, 0, 0, 0, 0, "Off", "2:off" }; sub2_choose(&x); } CHECK(!kept[0], "off is kept"); film(); snprintf(P.curSub, sizeof P.curSub, "emb:1"); sub2_auto(); CHECK(P.s2Done && !sub2_kind(), "none wanted"); P.isTrailer = 1; sub2_emb(2, "en"); DRAW(11, "");
  sub2_off(); free(A.items); free(B.items); printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
