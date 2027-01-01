/* The page to pick from (see catpick.h). The groups at the side, the choices beside them in a grid, both scrolled just
   enough to show the highlight and what is next to it; the screen it came from stays under it, dark. */
#include "screens/catpick.h"
#include "core/anim.h"
#include "core/app.h"
#include "core/hit.h"
#include "core/i18n.h"
#include "core/keys.h"
#include "ui/gfx.h"
#include "ui/glass.h"
#include "ui/icon.h"
#include "ui/picklist.h"
#include "ui/sound.h"
#include "ui/text.h"
#include "ui/widgets.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define X0 96.0f
#define X1 (SB_W - 96.0f)
#define TOP 196.0f
#define BOT 980.0f
#define SW 400.0f          /* the groups' list */
#define SG 56.0f
#define SH 66.0f           /* a group, and the next one along */
#define SSTEP 74.0f
#define CH2 104.0f         /* a choice with a second line, and with one */
#define CH1 80.0f
#define CG 18.0f
static struct { int open, closing, cur, ch, two; char head[96]; CatPick *c; void (*pick)(int); PickList l; Tween op; float sy, gy, sto, gto; Nudge nudge; } P; /* sy, gy: the first group and line drawn, gliding to sto, gto */
static Screen page;
static const char *grp_of(int i, void *ud) { (void)ud; return P.c[i].group; }
CatPick *catpick_room(int n) { if (n < 1 || n > PL_MAX) return NULL; if (!P.c && !(P.c = malloc(sizeof *P.c * PL_MAX))) return NULL; memset(P.c, 0, sizeof *P.c * (size_t)n); return P.c; }
int catpick_is_open(void) { return P.open; }
static float mx(float x, float w) { return app_rtl() ? SB_W - x - w : x; }
static float gx0(void) { return P.l.side ? X0 + SW + SG : X0; }
static float ch(void) { return P.two ? CH2 : CH1; }
static float cw(void) { return (X1 - gx0() - (P.l.cols - 1) * CG) / P.l.cols; }
static float gview(void) { return (BOT - TOP + CG) / (ch() + CG); }
static float sview(void) { return (BOT - TOP + SSTEP - SH) / SSTEP; }
static float gwant(float v) { return pl_scroll(v, P.l.at / P.l.cols, (P.l.ns + P.l.cols - 1) / P.l.cols, floorf(gview())); }
static float swant(float v) { return pl_scroll(v, P.l.g, P.l.ng + 1, floorf(sview())); }
void catpick_open(const char *heading, int n, int cur, int channels, void (*pick)(int)) {
  if (!P.c || n < 1 || app_overlay) return; int longest = 0, groups = 0; P.two = 0;
  for (int i = 0; i < n && i < PL_MAX; i++) { if (P.c[i].group[0]) groups = 1; if (P.c[i].group[0] || P.c[i].note[0]) P.two = 1; int w = (int)text_width(P.c[i].title, 28, 700, 0); if (w > longest) longest = w; }
  snprintf(P.head, sizeof P.head, "%s", heading); P.cur = cur; P.ch = channels; P.pick = pick;
  pl_init(&P.l, groups ? grp_of : NULL, NULL, n, groups ? 3 : longest > 330 ? 3 : 4, cur);
  P.open = 1; P.closing = 0; P.gy = P.gto = gwant(0); P.sy = P.sto = swant(0); tween_set(&P.op, 0); tween_to(&P.op, 1, 0.24f, EASE_CSS_EASEOUT); app_overlay = &page; sound_focus(); }
static void close_(void) { if (!P.open) return; P.open = 0; P.closing = 1; if (app_overlay == &page) app_overlay = NULL; tween_to(&P.op, 0, 0.18f, EASE_IN_OUT); }
static int key(int k) {
  if (!P.open) { if (app_overlay == &page) app_overlay = NULL; return -1; }
  if (k == K_BACK) { close_(); return 1; }
  if (k == K_OK) { if (P.l.inSide) { if (pl_move(&P.l, 1, 0)) sound_focus(); return 1; }
    int c = pl_choice(&P.l); if (c < 0) return 1; sound_play(SND_TOGGLE); close_(); if (c != P.cur && P.pick) P.pick(c); return 1; }
  int dx = k == K_RIGHT ? 1 : k == K_LEFT ? -1 : 0, dy = k == K_DOWN ? 1 : k == K_UP ? -1 : 0;
  if (k == K_CH_UP || k == K_CH_DOWN) { int moved = 0; for (int i = 0; i < (int)gview() - 1; i++) moved |= pl_move(&P.l, 0, k == K_CH_UP ? -1 : 1); if (moved) sound_focus(); return 1; } /* (a page at a time) */
  if (!dx && !dy) return 1;
  int g = P.l.g; if (pl_move(&P.l, dx, dy)) sound_focus(); else nudge_start(&P.nudge, k);
  if (P.l.g != g) P.gy = P.gto = gwant(0);
  return 1; }
static void tick(float dt) { tween_tick(&P.op, dt); nudge_tick(&P.nudge, dt); if (!P.open) { if (P.closing && P.op.v < 0.001f) P.closing = 0; return; }
  float k = fminf(1, dt * 14); P.gto = gwant(P.gto); P.sto = swant(P.sto); P.gy += (P.gto - P.gy) * k; P.sy += (P.sto - P.sy) * k; }
static void hit_group(int g, int b) { (void)b; if (P.open) { int was = P.l.g; P.l.inSide = 1; pl_group(&P.l, g); if (P.l.g != was) P.gy = P.gto = gwant(0); } }
static void hit_cell(int c, int b) { (void)b; if (P.open) pl_point(&P.l, c); }
static void words(const char *t, float x, float y, float w, float h, int px, int wt, uint32_t col, float lift) { int rtl = app_rtl(); text_draw(t, rtl ? x + w : x, y + h / 2 - text_line_height(px) / 2.0f - lift, px, wt, col, 0, w, rtl ? ALIGN_RIGHT : ALIGN_LEFT); }
static void draw(void) {
  float a = P.op.v; if (a <= 0.001f || !P.c) return; int rtl = app_rtl(), live = P.open; const PickList *l = &P.l; float rise = 18 * (1 - a);
  if (live) hit_shield(0, 0, SB_W, SB_H);
  gfx_opacity_push(a); gfx_rect(0, 0, SB_W, SB_H, col_alpha(PAGE, 0.965f)); gfx_offset_push(0, rise);
  text_draw(P.head, rtl ? X1 : X0, 92, 52, 800, WHITE_A(255), -0.5f, 1200, rtl ? ALIGN_RIGHT : ALIGN_LEFT);
  { char c[24]; snprintf(c, sizeof c, "%d", l->ns); text_draw(c, rtl ? X0 : X1, 108, 32, 600, WHITE_A(120), 0, 0, rtl ? ALIGN_LEFT : ALIGN_RIGHT); }
  /* the groups: all of them first, then each with how many it has */
  if (l->side) { float x = mx(X0, SW); gfx_clip_push(x - 12, TOP - 12, SW + 24, BOT - TOP + 24);
    for (int g = 0; g <= l->ng; g++) { float y = TOP + (g - P.sy) * SSTEP; if (y > BOT + 12 || y + SH < TOP - 12) continue; int on = g == l->g, f = on && l->inSide; float X = x + (f ? nudge_x(&P.nudge) : 0), Y = y + (f ? nudge_y(&P.nudge) : 0); char n[12]; snprintf(n, sizeof n, "%d", l->count[g]);
      if (f) lglass_accent(X, Y, SW, SH, 20, 1); else if (on) { gfx_rrect(X, Y, SW, SH, 20, WHITE_A(30)); gfx_ring(X, Y, SW, SH, 20, 1.5f, WHITE_A(60)); }
      uint32_t tc = f ? ACC_FG : WHITE_A(on ? 255 : 185); float nw = text_width(n, 22, 600, 0);
      words(g ? P.c[pl_first_of(l, g)].group : T("All addons"), rtl ? X + 24 + nw + 16 : X + 24, Y, SW - 48 - nw - 16, SH, 27, on ? 700 : 500, tc, 0);
      text_draw(n, rtl ? X + 24 : X + SW - 24, Y + SH / 2 - text_line_height(22) / 2.0f, 22, 600, f ? col_alpha(ACC_FG, 0.75f) : WHITE_A(110), 0, 0, rtl ? ALIGN_LEFT : ALIGN_RIGHT);
      if (live && y > TOP - SH / 2 && y + SH / 2 < BOT) hit_add(x, y, SW, SH, hit_group, NULL, g, 0); }
    gfx_clip_pop(); }
  /* the choices */
  float w = cw(), h = ch(), x0 = gx0(); gfx_clip_push(mx(x0, X1 - x0) - 14, TOP - 14, X1 - x0 + 28, BOT - TOP + 28);
  for (int i = 0; i < l->ns; i++) { int c = l->shown[i]; float y = TOP + ((float)(i / l->cols) - P.gy) * (h + CG); if (y > BOT + 14 || y + h < TOP - 14) continue;
    float x = mx(x0 + (i % l->cols) * (w + CG), w); int f = i == l->at && !l->inSide, cur = c == P.cur; float X = x + (f ? nudge_x(&P.nudge) : 0), Y = y + (f ? nudge_y(&P.nudge) : 0); const CatPick *it = &P.c[c];
    if (f) lglass_accent(X, Y, w, h, 22, 1); else { gfx_rrect(X, Y, w, h, 22, WHITE_A(cur ? 34 : 16)); gfx_ring(X, Y, w, h, 22, cur ? 2 : 1, cur ? col_alpha(ACC2, 0.9f) : WHITE_A(26)); }
    char sub[136]; const char *gr = l->g ? "" : it->group; snprintf(sub, sizeof sub, "%s%s%s", gr, *gr && it->note[0] ? " \xc2\xb7 " : "", it->note); /* (its addon, unless they all are of the one chosen) */
    float in = 24, ck = cur ? 40 : 0, tx = rtl ? X + in + ck : X + in, tw = w - 2 * in - ck; uint32_t tc = f ? ACC_FG : WHITE_A(245);
    words(it->title, tx, Y, tw, h, 28, 700, tc, sub[0] ? 17 : 0); if (sub[0]) words(sub, tx, Y, tw, h, 21, 500, f ? col_alpha(ACC_FG, 0.78f) : WHITE_A(135), -20);
    if (cur) icon_draw("check", rtl ? X + in - 4 : X + w - in - 24, Y + h / 2 - 14, 28, f ? ACC_FG : ACC2);
    if (live && y > TOP - h / 2 && y + h / 2 < BOT) hit_add(x, y, w, h, hit_cell, NULL, c, 0); }
  gfx_clip_pop();
  { float x = rtl ? X1 : X0, y = 1032; float d = key_hint(x, y, K_OK, T("Choose"), WHITE_A(170), rtl); x += (rtl ? -1 : 1) * (d + 44); d = key_hint(x, y, K_BACK, T("Close"), WHITE_A(170), rtl); x += (rtl ? -1 : 1) * (d + 44);
    if (P.ch) key_hint(x, y, KH_CH, T("In Discover: the next catalog, or the one before"), WHITE_A(170), rtl); }
  gfx_offset_pop(); gfx_opacity_pop(); }
static int origin(float *x, float *y) { *x = (float)(P.l.inSide ? -1 : P.l.at); *y = (float)P.l.g; return 1; }
static Screen page = { .key = key, .tick = tick, .draw = draw, .origin = origin };
