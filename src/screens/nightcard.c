#include "screens/nightcard.h"
#include "core/hit.h"
#include "core/i18n.h"
#include "core/keys.h"
#include "core/tonight.h"
#include "screens/player.h"
#include "ui/gfx.h"
#include "ui/glass.h"
#include "ui/icon.h"
#include "ui/sound.h"
#include "ui/text.h"
#include "ui/widgets.h"
#include <stdio.h>
#include <string.h>
#define CW 1120.0f
#define PAD 50.0f
#define RH 72.0f
#define GAP 8.0f
static struct { int on, f, bin, held, changed; Tween op, y; Nudge nudge; } C; /* f: the row (the last one: Start now); held: it moves with Up and Down */
static int rows(void) { return tonight_n() + 1; }
static void close_(void) { if (!C.on) return; C.on = 0; if (app_overlay == &nightScreen) app_overlay = NULL; tween_to(&C.op, 0, 0.18f, EASE_CSS_EASE); if (C.changed) app_refresh_boards(); }
void nightcard_open(const Item *it) {
  int full = 0, none = 0; if (it) { int n = tonight_n(), r = tonight_add(it); full = r < 0 && n >= TONIGHT_MAX; none = r < 0 && !full; C.changed = tonight_n() != n; } else C.changed = 0;
  if (!tonight_n()) { toast(T("Nothing left to watch of it"), 2600, NULL); return; } if (full) toast(T("There is no more room tonight"), 2600, NULL); else if (none) toast(T("Nothing left to watch of it"), 2600, NULL);
  C.on = 1; C.bin = C.held = 0; C.f = rows() - 1; app_overlay = &nightScreen; tween_set(&C.y, (float)C.f); tween_set(&C.op, 0); tween_to(&C.op, 1, 0.25f, EASE_CSS_EASE); }
static void act(void) {
  int n = tonight_n(); if (C.f >= n) { NightItem x; if (!tonight_at(0, &x) || !x.vid[0]) { nudge_start(&C.nudge, K_RIGHT); return; } C.changed = 1; close_(); player_night(&x); return; }
  sound_play(SND_TOGGLE); if (C.bin) { tonight_remove(C.f); C.changed = 1; C.bin = 0; if (!tonight_n()) close_(); return; } C.held = !C.held; }
static int key(int k) {
  if (!C.on) { if (app_overlay == &nightScreen) app_overlay = NULL; return -1; } int n = tonight_n(), f0 = C.f, b0 = C.bin, m = k; /* (right to left: the key comes mirrored already) */
  if (k == K_EXIT || k == K_BACK) { if (C.held) C.held = 0; else close_(); return 1; } if (k == K_OK) { act(); return 1; } if (k == K_PLAY || k == K_PLAYPAUSE) { C.f = n; C.held = C.bin = 0; act(); return 1; }
  if (C.held) { int to = C.f + (k == K_DOWN ? 1 : k == K_UP ? -1 : 0); if (to != C.f && to >= 0 && to < n) { tonight_move(C.f, to); C.f = to; C.changed = 1; sound_focus(); } else nudge_start(&C.nudge, k); return 1; }
  if (k == K_DOWN && C.f + 1 < rows()) C.f++; else if (k == K_UP && C.f > 0) C.f--; else if (m == K_RIGHT && C.f < n) C.bin = 1; else if (m == K_LEFT) C.bin = 0; if (C.f >= n) C.bin = 0;
  if (C.f != f0 || C.bin != b0) sound_focus(); else nudge_start(&C.nudge, k); return 1; }
static void tick(float dt) {
  if (C.on && app_overlay != &nightScreen) close_(); if (C.on) { int n = tonight_n(); if (tonight_tick(app_now())) { C.changed = 1; if (!tonight_n()) { close_(); toast(T("Nothing left to watch of it"), 2600, NULL); } else if (tonight_n() < n) { C.f = rows() - 1; C.held = C.bin = 0; toast(T("Nothing left to watch of it"), 2600, NULL); } } }
  tween_tick(&C.op, dt); tween_to(&C.y, (float)C.f, 0.18f, EASE_OUT); tween_tick(&C.y, dt); nudge_tick(&C.nudge, dt); }
static void on_row(int i, int b) { if (C.held) return; C.f = i; C.bin = b; }
static void on_act(int i, int b) { on_row(i, b); act(); }
static void draw(void) {
  float a = C.op.v; if (a <= 0.004f) return; int rtl = app_rtl(), al = rtl ? ALIGN_RIGHT : ALIGN_LEFT, n = tonight_n(); float W = CW, H = 172 + (n + 1) * (RH + GAP) + 34, x = SB_W / 2 - W / 2, y = SB_H / 2 - H / 2 + 26 * (1 - a), ex = rtl ? x + W - PAD : x + PAD, tw = W - 2 * PAD; time_t now = time(NULL); char hm[24];
  if (C.on) hit_shield(0, 0, SB_W, SB_H); gfx_opacity_push(a); gfx_rect(0, 0, SB_W, SB_H, BLACK_A(170)); gfx_offset_push(nudge_x(&C.nudge), nudge_y(&C.nudge)); gfx_shadow(x, y + 18, W, H, 40, 60, BLACK_A(130)); gfx_rrect(x, y, W, H, 40, RGBA(18, 16, 28, 246)); gfx_ring(x, y, W, H, 40, 1, WHITE_A(36));
  text_draw(T("A night in a row"), ex, y + 36, 42, 800, WHITE_A(255), -0.5f, tw, al); tonight_hm(tonight_start(n, now), hm, sizeof hm);
  text_draw(C.held ? T("Up and Down move it, OK puts it down") : T1("One after the other, by itself. Started now, it ends at {time}", "time", hm), ex, y + 96, 26, 500, C.held ? ACC2 | 0xff000000u : WHITE_A(170), 0, tw, al);
  float y0 = y + 152, rx = x + PAD - 14, rw = tw + 28, bx = rtl ? rx : rx + rw - RH;
  { float fx = rx, fw = rw; if (C.f < n) { fw = C.bin ? RH : rw - RH - 10; fx = C.bin ? bx : rtl ? rx + RH + 10 : rx; } lglass_accent(fx, y0 + C.y.v * (RH + GAP), fw, RH, 22, 1); }
  for (int i = 0; i <= n; i++) { float ry = y0 + i * (RH + GAP); int f = i == C.f, mf = f && !C.bin; uint32_t c = mf ? ACC_FG : WHITE_A(235);
    if (i == n) { const char *s = T("Start now"); float w = 44 + text_width(s, 29, 700, 0), sx = x + W / 2 - w / 2; if (!f) gfx_rrect(rx, ry, rw, RH, 22, WHITE_A(16)); icon_draw("play", rtl ? sx + w - 30 : sx, ry + RH / 2 - 15, 30, c); text_draw(s, rtl ? sx + w - 44 : sx + 44, ry + (RH - text_line_height(29)) / 2, 29, 700, c, 0, 0, al); if (C.on) hit_add(rx, ry, rw, RH, on_row, on_act, i, 0); continue; }
    NightItem t; tonight_at(i, &t); tonight_hm(tonight_start(i, now), hm, sizeof hm); float tx = rtl ? x + W - PAD : x + PAD, hw = 128; char mn[40]; sb_fmt_runtime(tonight_minutes(i), mn, sizeof mn); float mw = text_width(mn, 24, 550, 0), sw = t.se[0] ? text_width(t.se, 24, 650, 0) + 18 : 0, nw = rw - RH - 24 - hw - mw - 40 - sw - 14;
    if (f && C.held) gfx_ring(rx - 3, ry - 3, rw - RH - 4, RH + 6, 25, 3, WHITE_A(200));
    text_draw(hm, tx, ry + (RH - text_line_height(27)) / 2, 27, 700, mf ? c : ACC2 | 0xff000000u, 0, hw - 10, al); float nx = rtl ? tx - hw : tx + hw, lw = text_width(t.name, 28, 650, 0); if (lw > nw) lw = nw; text_draw(t.name, nx, ry + (RH - text_line_height(28)) / 2, 28, 650, c, 0, nw, al);
    if (sw > 0) text_draw(t.se, rtl ? nx - lw - 18 : nx + lw + 18, ry + (RH - text_line_height(24)) / 2, 24, 650, col_alpha(c, 0.75f), 0, 0, al);
    text_draw(mn, rtl ? bx + RH + 24 : bx - 24, ry + (RH - text_line_height(24)) / 2, 24, 550, col_alpha(c, 0.75f), 0, 0, rtl ? ALIGN_LEFT : ALIGN_RIGHT); icon_draw("close", bx + RH / 2 - 15, ry + RH / 2 - 15, 30, f && C.bin ? ACC_FG : WHITE_A(f ? 200 : 90));
    if (C.on) { hit_add(rtl ? rx + RH + 10 : rx, ry, rw - RH - 10, RH, on_row, on_act, i, 0); hit_add(bx, ry, RH, RH, on_row, on_act, i, 1); } }
  gfx_offset_pop(); gfx_opacity_pop(); }
Screen nightScreen = { NULL, NULL, key, tick, draw, NULL, NULL, NULL, NULL };
