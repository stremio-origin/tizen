#include "screens/castrow.h"
#include "core/app.h"
#include "core/i18n.h"
#include "core/keys.h"
#include "ui/gfx.h"
#include "ui/img.h"
#include "ui/sound.h"
#include "ui/text.h"
#include "ui/widgets.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#define D 176.0f    /* a face */
#define STEP 236.0f
#define X0 96.0f
#define PH 452.0f   /* the panel */
static struct { int on, known, n, sel; char sub[320]; CastWho w[CASTROW_MAX]; Tween a, x; Nudge nudge; float y; } Q;
void castrow_open(const char *sub) { Q.on = 1; Q.known = Q.n = Q.sel = 0; snprintf(Q.sub, sizeof Q.sub, "%s", sub ? sub : ""); tween_set(&Q.x, 0); tween_to(&Q.a, 1, 0.3f, EASE_CSS_EASE); }
void castrow_set(const CastWho *l, int n) {
  if (n > CASTROW_MAX) n = CASTROW_MAX; Q.known = 1; Q.n = 0; Q.sel = 0; for (int i = 0; i < n; i++) if (l[i].spoke < 0) Q.w[Q.n++] = l[i];
  for (int i = 0; i < n; i++) if (l[i].spoke >= 0) { int at = 0; while (at < Q.n && Q.w[at].spoke >= l[i].spoke) at++; memmove(Q.w + at + 1, Q.w + at, sizeof Q.w[0] * (size_t)(Q.n - at)); Q.w[at] = l[i]; Q.n++; } }
void castrow_close(void) { if (!Q.on) return; Q.on = 0; tween_to(&Q.a, 0, 0.2f, EASE_CSS_EASE); }
int castrow_on(void) { return Q.on; }
int castrow_loading(void) { return Q.on && !Q.known; }
CastWho *castrow_at(int i) { return i >= 0 && i < Q.n ? &Q.w[i] : NULL; }
const CastWho *castrow_sel(void) { return Q.sel < Q.n ? &Q.w[Q.sel] : NULL; }
static void go(int i) { Q.sel = i; sound_focus(); float vis = floorf((SB_W - 2 * X0 + STEP - D) / STEP), first = Q.x.to / STEP; if (i < first) first = (float)i; if (i > first + vis - 1) first = i - vis + 1; tween_to(&Q.x, first * STEP, 0.28f, EASE_OUT); }
int castrow_key(int k) {
  if (!Q.on) return CASTROW_NONE; if (k == K_BACK || k == K_PLAY || k == K_PLAYPAUSE) return CASTROW_CLOSE; if (k == K_OK) return Q.sel < Q.n ? CASTROW_PICK : CASTROW_NONE;
  int to = Q.sel + (k == K_RIGHT ? 1 : k == K_LEFT ? -1 : 0); if (k == K_UP || k == K_DOWN) return CASTROW_CLOSE; if (to != Q.sel && to >= 0 && to < Q.n) go(to); else if (k == K_LEFT || k == K_RIGHT) nudge_start(&Q.nudge, k); return CASTROW_NONE; }
int castrow_ptr(float x, float y, int down) { if (!Q.on) return CASTROW_NONE; if (y < Q.y) return down ? CASTROW_CLOSE : CASTROW_NONE; float px = app_rtl() ? SB_W - x : x; int i = (int)floorf((px - X0 + Q.x.v + (STEP - D) / 2) / STEP); if (i < 0 || i >= Q.n) return CASTROW_NONE; if (i != Q.sel) { Q.sel = i; sound_focus(); } return down ? CASTROW_PICK : CASTROW_NONE; }
void castrow_tick(float dt) { tween_tick(&Q.a, dt); tween_tick(&Q.x, dt); nudge_tick(&Q.nudge, dt); }
static void nobody(float x, float y) { gfx_circle(x + D / 2, y + D / 2, D / 2, RGB(0x24, 0x21, 0x2e)); gfx_circle(x + D / 2, y + D * 0.39f, D * 0.17f, WHITE_A(41)); gfx_clip_push(x, y, D, D * 0.9f); gfx_rrect(x + D * 0.18f, y + D * 0.63f, D * 0.64f, D * 0.56f, D * 0.3f, WHITE_A(41)); gfx_clip_pop(); }
void castrow_draw(void) {
  float a = Q.a.v; if (a <= 0.004f) return; int rtl = app_rtl(), al = rtl ? ALIGN_RIGHT : ALIGN_LEFT; float y = SB_H - PH + 40 * (1 - a), ex = rtl ? SB_W - X0 : X0; Q.y = y;
  gfx_opacity_push(a); gfx_rrect_v(0, y - 200, SB_W, 200, 0, BLACK_A(0), BLACK_A(205)); gfx_rect(0, y, SB_W, PH, BLACK_A(205));
  const CastWho *s = castrow_sel(); text_draw(T("Who’s in it"), ex, y - 6, 40, 800, WHITE_A(255), -0.5f, 0, al); if (Q.sub[0]) text_draw(Q.sub, ex, y + 48, 24, 500, WHITE_A(165), 0, SB_W - 2 * X0, al);
  float fy = y + 104; const int S = (int)D;
  if (!Q.known) for (int i = 0; i < 7; i++) gfx_circle(rtl ? SB_W - X0 - i * STEP - D / 2 : X0 + i * STEP + D / 2, fy + D / 2, D / 2, WHITE_A(22));
  else if (!Q.n) text_draw(T("Nobody is listed for this title"), ex, fy + 50, 30, 600, WHITE_A(200), 0, SB_W - 2 * X0, al);
  gfx_offset_push(nudge_x(&Q.nudge), 0);
  for (int i = 0; i < Q.n; i++) { const CastWho *w = &Q.w[i]; float at = X0 + i * STEP - Q.x.v; if (at < -STEP || at > SB_W + 20) continue; float x = rtl ? SB_W - at - D : at, cx = x + D / 2, ty = fy + D + 14; int f = i == Q.sel && Q.on;
    int bad = !w->img[0] || img_shaped_failed(w->img, S, S, D / 2, 2); GLuint t = bad ? 0 : img_get_shaped(w->img, S, S, D / 2, 2); if (t) gfx_image(t, x, fy, D, D, D / 2, WHITE_A(255), 0, 0, 1, 1); else if (bad) nobody(x, fy); else gfx_circle(cx, fy + D / 2, D / 2, WHITE_A(22));
    if (f) gfx_ring(x - 7, fy - 7, D + 14, D + 14, D / 2 + 7, 4, ACC2 | 0xff000000u);
    text_draw(w->name, cx, ty, 24, f ? 750 : 650, WHITE_A(f ? 255 : 220), 0, STEP - 16, ALIGN_CENTER); if (w->role[0]) text_draw(w->role, cx, ty + 34, 21, 500, WHITE_A(160), 0, STEP - 16, ALIGN_CENTER);
    if (w->spoke >= 0) text_draw(T("Just spoke"), cx, ty + 66, 20, 700, ACC2 | 0xff000000u, 0, STEP - 16, ALIGN_CENTER); }
  gfx_offset_pop();
  if (s) { char l[200]; snprintf(l, sizeof l, "%s", T1("What else {name} was in", "name", s->name)); key_hint(rtl ? X0 : SB_W - X0, y + 18, K_OK, l, WHITE_A(190), !rtl); }
  gfx_opacity_pop(); }
