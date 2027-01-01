#include "screens/linecard.h"
#include "core/app.h"
#include "core/i18n.h"
#include "core/keys.h"
#include "ui/gfx.h"
#include "ui/text.h"
#include "ui/widgets.h"
#include <stdio.h>
#include <string.h>
#define LW 1240.0f
#define PAD 40.0f
#define LH 46.0f
static struct { int on, what, at, n; char t[420]; Tween a; Nudge nudge; float y, h; } C;
void linecard_open(void) { C.on = 1; C.what = LINECARD_WAIT; C.at = -1; C.n = 0; C.t[0] = 0; tween_to(&C.a, 1, 0.25f, EASE_CSS_EASE); }
void linecard_show(int what, const char *line, int at, int n) { if (!C.on) return; C.what = what; C.at = at; C.n = n; snprintf(C.t, sizeof C.t, "%s", line ? line : ""); }
void linecard_end(int k) { nudge_start(&C.nudge, k); }
void linecard_close(void) { if (!C.on) return; C.on = 0; tween_to(&C.a, 0, 0.18f, EASE_CSS_EASE); }
int linecard_on(void) { return C.on; }
int linecard_ptr(float x, float y, int down) { if (!C.on || !down || y < C.y || y > C.y + C.h || x < SB_W / 2 - LW / 2 || x > SB_W / 2 + LW / 2) return 0; int right = x > SB_W / 2; return right != app_rtl() ? 1 : -1; }
void linecard_tick(float dt) { tween_tick(&C.a, dt); nudge_tick(&C.nudge, dt); }
void linecard_draw(void) {
  float a = C.a.v; if (a <= 0.004f) return; int rtl = app_rtl(); const char *t = C.what == LINECARD_WAIT ? T("Reading the subtitles\xe2\x80\xa6") : C.what == LINECARD_NO ? T("No subtitles to go through") : C.t[0] ? C.t : "\xe2\x80\xa6";
  float tw = LW - 2 * PAD; int nl = text_wrap_count(t, tw, 3, 34, 650, 0); if (nl < 1) nl = 1; float h = 30 + 34 + 14 + nl * LH + 22 + 40 + 22, x = SB_W / 2 - LW / 2, y = 54 - 24 * (1 - a); C.y = y; C.h = h;
  gfx_opacity_push(a); gfx_offset_push(nudge_x(&C.nudge), nudge_y(&C.nudge)); gfx_shadow(x, y + 14, LW, h, 32, 50, BLACK_A(120)); gfx_rrect(x, y, LW, h, 32, RGBA(18, 16, 28, 226)); gfx_ring(x, y, LW, h, 32, 1, WHITE_A(34));
  text_draw(T("Line by line"), rtl ? x + LW - PAD : x + PAD, y + 28, 24, 700, ACC2 | 0xff000000u, 0, tw / 2, rtl ? ALIGN_RIGHT : ALIGN_LEFT);
  if (C.what == LINECARD_READY && C.at >= 0) { char b[32]; snprintf(b, sizeof b, "%d / %d", C.at + 1, C.n); text_draw(b, rtl ? x + PAD : x + LW - PAD, y + 28, 24, 600, WHITE_A(140), 0, 0, rtl ? ALIGN_LEFT : ALIGN_RIGHT); }
  text_draw_wrapped(t, SB_W / 2, y + 78, tw, 3, 34, 650, WHITE_A(C.what == LINECARD_READY && C.t[0] ? 250 : 170), 0, ALIGN_CENTER, LH);
  float ky = y + h - 22 - 20; key_hint(rtl ? x + LW - PAD : x + PAD, ky, rtl ? K_RIGHT : K_LEFT, T("The line just said"), WHITE_A(190), rtl); key_hint(rtl ? x + PAD : x + LW - PAD, ky, rtl ? K_LEFT : K_RIGHT, T("The next line"), WHITE_A(190), !rtl);
  gfx_offset_pop(); gfx_opacity_pop(); }
