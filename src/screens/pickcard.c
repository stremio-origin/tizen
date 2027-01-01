#include "screens/pickcard.h"
#include "core/hit.h"
#include "core/i18n.h"
#include "core/keys.h"
#include "core/pickme.h"
#include "core/profiles.h"
#include "core/store.h"
#include "core/tmdb.h"
#include "ui/gfx.h"
#include "ui/glass.h"
#include "ui/img.h"
#include "ui/sound.h"
#include "ui/text.h"
#include "ui/widgets.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CW 1240.0f
#define PAD 56.0f
#define CHIP 56.0f
#define RH 698.0f /* the title found: the card is its picture, 16:9 */
#define MAXB 40
enum { G_WHO, G_TYPE, G_TIME, G_GENRE, G_GO, G_OPEN, G_NEXT, G_CHANGE };
static const int MINS[3][5] = { { 0, 30, 60, 90, 120 }, { 0, 90, 120, 150, -1 }, { 0, 30, 45, 60, -1 } }; /* the times to choose from: either, films (hardly any is under an hour), an episode */
static int min_ok(int type, int m) { for (int i = 0; i < 5; i++) if (MINS[type][i] == m) return m >= 0; return 0; }
typedef struct { int g, v; float x, y, w, h; char lb[96]; } Btn;
static struct { int on, stage, keep, f, nb, ng, st; Btn b[MAXB]; float h, ly[4]; char gen[24][96], person[16]; int nw; struct { char id[40], lb[96]; } who[8]; PickAsk a; TmdbWait tw; Tween op, sw; Nudge nudge; } C; /* stage: 0 asking, 1 the title; keep: a title's page was opened from here */

static void people(void) { /* who else it can be for: the account's other profiles */
  C.nw = 0; for (int i = 0; i < profiles_count() && C.nw < 8; i++) { const Profile *p = profiles_at(i); if (!p || !strcmp(p->id, profiles_active())) continue; snprintf(C.who[C.nw].id, sizeof C.who[0].id, "%s", p->id); if (p->name[0]) snprintf(C.who[C.nw].lb, sizeof C.who[0].lb, "%s", T1("Me and {name}", "name", p->name)); else snprintf(C.who[C.nw].lb, sizeof C.who[0].lb, "%s", T("Me and the main profile")); C.nw++; } }
static void load(void) { memset(&C.a, 0, sizeof C.a); { const char *w = store_get("pickWho", ""); for (int i = 0; i < C.nw; i++) if (!strcmp(C.who[i].id, w)) snprintf(C.a.who, sizeof C.a.who, "%s", w); } const char *s = store_get("pickAsk", ""); int t = 0, m = 0, n = 0; if (sscanf(s, "%d|%d|%n", &t, &m, &n) == 2 && n && t >= 0 && t <= PICK_SERIES) { C.a.type = t; if (min_ok(t, m)) C.a.minutes = m; for (int i = 0; i < C.ng; i++) if (!strcmp(C.gen[i], s + n)) snprintf(C.a.genre, sizeof C.a.genre, "%s", s + n); } }
static void save(void) { char b[160]; snprintf(b, sizeof b, "%d|%d|%s", C.a.type, C.a.minutes, C.a.genre); store_set("pickAsk", b); store_set("pickWho", C.a.who); }
static int chosen(const Btn *b) { return b->g == G_WHO ? (b->v < 0 ? !C.a.who[0] : !strcmp(C.a.who, C.who[b->v].id)) : b->g == G_TYPE ? C.a.type == b->v : b->g == G_TIME ? C.a.minutes == b->v : b->g == G_GENRE ? (b->v < 0 ? !C.a.genre[0] : !strcmp(C.a.genre, C.gen[b->v])) : 0; }
static Btn *put(int g, int v, const char *lb, float *x, float *y, float h) { /* the next in its row, on a new line when it does not fit */
  if (C.nb >= MAXB) return NULL; Btn *b = &C.b[C.nb++]; b->g = g; b->v = v; b->h = h; snprintf(b->lb, sizeof b->lb, "%s", lb); b->w = text_width(lb, 26, 650, 0) + (g >= G_GO ? 88 : 52); if (b->w > CW - 2 * PAD) b->w = CW - 2 * PAD;
  if (*x > PAD && *x + b->w > CW - PAD) { *x = PAD; *y += h + 12; } b->x = *x; b->y = *y; *x += b->w + 12; return b; }
static void layout(void) { /* places inside the card, left to right (mirrored as they are drawn) */
  C.nb = 0; float x = PAD, y = 176; char t[48];
  if (C.stage) { int st = pick_state(); y = RH - 48 - 68; if (st == PICK_FOUND) { put(G_OPEN, 0, T("Open"), &x, &y, 68); put(G_NEXT, 0, T("Another one"), &x, &y, 68); } put(G_CHANGE, 0, T("Change"), &x, &y, 68); C.h = RH; if (C.f >= C.nb) C.f = 0; return; }
  if (C.nw) { C.ly[G_WHO] = y; y += 38; put(G_WHO, -1, T("Just me"), &x, &y, CHIP); for (int i = 0; i < C.nw; i++) put(G_WHO, i, C.who[i].lb, &x, &y, CHIP); y += CHIP + 26; x = PAD; }
  C.ly[G_TYPE] = y; y += 38; put(G_TYPE, PICK_ANY, T("Either"), &x, &y, CHIP); put(G_TYPE, PICK_FILM, T("Films"), &x, &y, CHIP); put(G_TYPE, PICK_SERIES, T("Series"), &x, &y, CHIP);
  y += CHIP + 26; x = PAD; C.ly[G_TIME] = y; y += 38; for (int i = 0; i < 5; i++) { int m = MINS[C.a.type][i]; if (m < 0) break; if (m) sb_fmt_runtime(m, t, sizeof t); put(G_TIME, m, m ? t : T("No limit"), &x, &y, CHIP); }
  y += CHIP + 26; x = PAD; C.ly[G_GENRE] = y; y += 38; put(G_GENRE, -1, T("Any genre"), &x, &y, CHIP); for (int i = 0; i < C.ng; i++) put(G_GENRE, i, T(C.gen[i]), &x, &y, CHIP);
  y += CHIP + 34; x = PAD; put(G_GO, 0, T("Find one"), &x, &y, 68); C.h = y + 68 + 48; if (C.f >= C.nb) C.f = 0; }
static int first_of(int g) { int at = -1; for (int i = 0; i < C.nb; i++) if (C.b[i].g == g) { if (chosen(&C.b[i])) return i; if (at < 0) at = i; } return at < 0 ? 0 : at; }
static void stage(int s) { C.stage = s; C.f = 0; tween_set(&C.sw, 0); tween_to(&C.sw, 1, 0.28f, EASE_OUT); layout(); }

void pickcard_open(void) {
  if (C.on) return; if (strcmp(C.person, profiles_active())) { pick_stop(); C.keep = 0; snprintf(C.person, sizeof C.person, "%s", profiles_active()); } /* (found for another person) */ C.ng = pick_genres(C.gen, 24); people(); C.on = 1; load(); app_overlay = &pickScreen; tween_set(&C.op, 0); tween_to(&C.op, 1, 0.25f, EASE_CSS_EASE);
  int back = C.keep && pick_state() == PICK_FOUND; C.keep = 0; stage(back); if (!back) C.f = first_of(C.nw ? G_WHO : G_TYPE); }
static void close_(void) { if (!C.on) return; C.on = 0; if (!C.keep) pick_stop(); if (app_overlay == &pickScreen) app_overlay = NULL; tween_to(&C.op, 0, 0.18f, EASE_CSS_EASE); }
static void act(void) {
  if (C.f >= C.nb) return; const Btn b = C.b[C.f];
  if (b.g <= G_GENRE) { if (b.g == G_WHO) snprintf(C.a.who, sizeof C.a.who, "%s", b.v < 0 ? "" : C.who[b.v].id); else if (b.g == G_TYPE) { C.a.type = b.v; if (!min_ok(b.v, C.a.minutes)) C.a.minutes = 0; layout(); } else if (b.g == G_TIME) C.a.minutes = b.v; else snprintf(C.a.genre, sizeof C.a.genre, "%s", b.v < 0 ? "" : C.gen[b.v]); save(); C.f = first_of(b.g + 1); return; }
  if (b.g == G_GO) { pick_start(&C.a); stage(1); }
  else if (b.g == G_NEXT) { pick_next(); stage(1); }
  else if (b.g == G_CHANGE) { pick_stop(); stage(0); C.f = first_of(C.nw ? G_WHO : G_TYPE); }
  else if (b.g == G_OPEN) { const Item *p = pick_item(NULL); if (!p) return; Item it = *p; C.keep = 1; close_(); app_open_item(&it); } }
static int key(int k) {
  if (!C.on) { if (app_overlay == &pickScreen) app_overlay = NULL; return -1; } layout();
  if (k == K_BACK || k == K_EXIT) { if (k == K_BACK && C.stage) { pick_stop(); stage(0); C.f = C.nb - 1; } else close_(); return 1; }
  if (k == K_OK) { act(); return 1; }
  if (k != K_LEFT && k != K_RIGHT && k != K_UP && k != K_DOWN) return 1;
  const Btn *c = &C.b[C.f]; int to = -1; float cx = c->x + c->w / 2, best = 1e9f;
  if (k == K_LEFT || k == K_RIGHT) { int i = C.f + (k == K_RIGHT ? 1 : -1); if (i >= 0 && i < C.nb && C.b[i].y == c->y) to = i; }
  else for (int i = 0; i < C.nb; i++) { float dy = k == K_DOWN ? C.b[i].y - c->y : c->y - C.b[i].y; if (dy <= 1) continue; float d = dy * 100 + fabsf(C.b[i].x + C.b[i].w / 2 - cx); if (d < best) { best = d; to = i; } } /* (the line next to it, the nearest there) */
  if (to < 0) nudge_start(&C.nudge, k); else { if ((k == K_UP || k == K_DOWN) && C.b[to].g != c->g && C.b[to].g <= G_GENRE) to = first_of(C.b[to].g); C.f = to; } /* (into another question: on its own answer) */
  return 1; }
static void tick(float dt) {
  if (C.on && app_overlay != &pickScreen) { C.keep = 0; close_(); } /* (closed from elsewhere) */
  tween_tick(&C.op, dt); tween_tick(&C.sw, dt); nudge_tick(&C.nudge, dt); if (!C.on || !C.stage) return; pick_tick(app_now()); int st = pick_state(); if (st != C.st) { C.st = st; C.f = 0; layout(); } }
static void on_hit(int i, int b) { (void)b; if (i >= 0 && i < C.nb) C.f = i; }
static void draw(void) {
  float a = C.op.v; if (a <= 0.004f) return; layout(); int rtl = app_rtl(), al = rtl ? ALIGN_RIGHT : ALIGN_LEFT; float H = C.h, x = SB_W / 2 - CW / 2, y = SB_H / 2 - H / 2 + 26 * (1 - a), ex = rtl ? x + CW - PAD : x + PAD, tw = CW - 2 * PAD;
  hit_shield(0, 0, SB_W, SB_H); gfx_opacity_push(a); gfx_rect(0, 0, SB_W, SB_H, BLACK_A(170)); gfx_offset_push(nudge_x(&C.nudge), nudge_y(&C.nudge));
  gfx_shadow(x, y + 18, CW, H, 40, 60, BLACK_A(130)); gfx_rrect(x, y, CW, H, 40, RGBA(18, 16, 28, 244)); gfx_opacity_push(0.35f + 0.65f * C.sw.v); int mn = 0; const Item *it = C.stage ? pick_item(&mn) : NULL;
  if (it) { char u[512]; sb_bg_mid(it, u, sizeof u); GLuint t = u[0] && !img_shaped_failed(u, (int)CW, (int)RH, 40, 1) ? img_get_shaped(u, (int)CW, (int)RH, 40, 1) : 0; if (t) ph_picture(t, x, y, CW, RH, 40, WHITE_A(255));
    gfx_rrect_v(x, y, CW, H, 40, RGBA(10, 8, 18, t ? 30 : 0), RGBA(10, 8, 18, 250)); gfx_rrect_v(x, y + H * 0.42f, CW, H * 0.58f, 40, RGBA(10, 8, 18, 0), RGBA(10, 8, 18, 235)); }
  gfx_ring(x, y, CW, H, 40, 1, WHITE_A(36));
  if (!C.stage) { text_draw(T("Pick for me"), ex, y + 42, 46, 800, WHITE_A(255), -0.6f, tw, al); text_draw(T("Say how much time you have: out comes a title you haven\xe2\x80\x99t seen."), ex, y + 108, 26, 500, WHITE_A(170), 0, tw, al);
    const char *q[4] = { T("Who it is for"), T("Film or series"), T(C.a.type == PICK_SERIES ? "Length of an episode" : "Time you have"), T("Genre") }; for (int i = C.nw ? 0 : 1; i < 4; i++) text_draw(q[i], ex, y + C.ly[i], 22, 650, WHITE_A(150), 0, tw, al); }
  else if (it && !tmdb_wait(&C.tw, it->type, it->id, 1, TMDB_WAIT_HERO)) {} /* (its words in the app's language on their way: a moment, not first in English) */
  else if (it) { const TmdbLoc *L = tmdb_loc(it->type, it->id, 1); const char *name = L && L->name && *L->name ? L->name : it->name, *desc = L && L->overview && *L->overview ? L->overview : it->description; char ln[260], rt[40] = ""; if (mn > 0 && sb_runtime_min(it->metaLine) <= 0) sb_fmt_runtime(mn, rt, sizeof rt); snprintf(ln, sizeof ln, "%s   %s%s%s", T(!strcmp(it->type, "movie") ? "Films" : "Series"), it->metaLine, rt[0] && it->metaLine[0] ? "   " : "", rt);
    int n = desc[0] ? text_wrap_count(desc, tw, 3, 26, 450, 0) : 0; float ty = y + H - 48 - 68 - 30 - n * 36; if (n) text_draw_wrapped(desc, ex, ty, tw, 3, 26, 450, WHITE_A(215), 0, ALIGN_START, 36);
    text_draw(ln, ex, ty - 48, 26, 600, WHITE_A(190), 0, tw, al); text_draw(name, ex, ty - 124, 54, 800, WHITE_A(255), -0.8f, tw, al); }
  else { int none = pick_state() == PICK_NONE; text_draw_wrapped(none ? T("Nothing for these choices. Try more time, or another genre.") : T("Looking for one\xe2\x80\xa6"), ex, y + H / 2 - 60, tw, 2, 40, 700, WHITE_A(230), -0.4f, ALIGN_START, 52); }
  for (int i = 0; i < C.nb; i++) { const Btn *b = &C.b[i]; int foc = i == C.f && C.on, sel = chosen(b); float bx = rtl ? x + CW - b->x - b->w : x + b->x, by = y + b->y;
    if (foc) lglass_accent(bx, by, b->w, b->h, b->h / 2, 1); else if (sel) gfx_rrect(bx, by, b->w, b->h, b->h / 2, WHITE_A(222)); else gfx_rrect(bx, by, b->w, b->h, b->h / 2, WHITE_A(C.stage ? 40 : 22));
    if (foc && sel) gfx_ring(bx - 5, by - 5, b->w + 10, b->h + 10, b->h / 2 + 5, 3, WHITE_A(220)); /* (the answer it has now, under the highlight) */
    text_draw(b->lb, bx + b->w / 2, by + (b->h - text_line_height(26)) / 2, 26, 650, foc ? ACC_FG : sel ? RGB(24, 20, 36) : WHITE_A(235), 0, b->w - 24, ALIGN_CENTER); if (C.on) hit_add(bx, by, b->w, b->h, on_hit, NULL, i, 0); }
  gfx_opacity_pop(); gfx_offset_pop(); gfx_opacity_pop(); }
Screen pickScreen = { NULL, NULL, key, tick, draw, NULL, NULL, NULL, NULL };
