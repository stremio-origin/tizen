#include "screens/findcard.h"
#include "core/app.h"
#include "core/findline.h"
#include "core/i18n.h"
#include "core/keys.h"
#include "ui/gfx.h"
#include "ui/glass.h"
#include "ui/osk.h"
#include "ui/sound.h"
#include "ui/text.h"
#include "ui/widgets.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#define FW 1760.0f
#define FH 664.0f
#define KX 832.0f    /* the letters */
#define RH 92.0f
#define VIS 5
static struct { int on, side, sel, top, n, what; char q[48]; Osk k; FindText t; FindHit h[FIND_HITS]; Tween a, y; Nudge nudge; float rx, ry, rw; } F; /* side: 0 the letters, 1 what answers */
static void look(void) { F.n = find_query(&F.t, F.q, F.h, FIND_HITS); F.sel = F.top = 0; tween_set(&F.y, 0); if (!F.n) F.side = 0; }
void findcard_open(void) { find_drop(&F.t); F.on = 1; F.side = F.sel = F.top = F.n = 0; F.what = FINDT_WAIT; F.q[0] = 0; memset(&F.k, 0, sizeof F.k); osk_open(&F.k); tween_set(&F.y, 0); tween_to(&F.a, 1, 0.3f, EASE_CSS_EASE); }
void findcard_text(const Cue *c, int n, int what) { if (!F.on) return; find_take(&F.t, c, n); F.what = what; double at = F.side && F.sel < F.n ? F.h[F.sel].t : -1; int side = F.side; look(); if (side && F.n) { F.side = 1; for (int i = 0; i < F.n; i++) if (fabs(F.h[i].t - at) < 3) { F.sel = i; break; } F.top = F.sel >= VIS ? F.sel - VIS + 1 : 0; tween_set(&F.y, (float)(F.sel - F.top)); } } /* (the fuller text came while choosing: still on the same line) */
int findcard_what(void) { return F.what; }
void findcard_close(void) { if (!F.on) return; F.on = 0; find_drop(&F.t); tween_to(&F.a, 0, 0.2f, EASE_CSS_EASE); }
int findcard_on(void) { return F.on; }
double findcard_at(void) { return F.sel < F.n ? F.h[F.sel].t : 0; }
static void across(int k) { if (F.n) { F.side = 1; sound_focus(); } else nudge_start(&F.nudge, k); }
int findcard_key(int k) {
  if (!F.on) return FINDCARD_NONE; if (k == K_PLAY || k == K_PLAYPAUSE) return FINDCARD_CLOSE; int to = app_rtl() ? K_LEFT : K_RIGHT, back = app_rtl() ? K_RIGHT : K_LEFT;
  if (F.side) { if (k == K_OK) return FINDCARD_GO; if (k == K_BACK || k == back) { F.side = 0; sound_focus(); return FINDCARD_NONE; } int s = F.sel + (k == K_DOWN ? 1 : k == K_UP ? -1 : 0);
    if (s == F.sel || s < 0 || s >= F.n) { nudge_start(&F.nudge, k); return FINDCARD_NONE; } F.sel = s; if (s < F.top) F.top = s; if (s >= F.top + VIS) F.top = s - VIS + 1; tween_to(&F.y, (float)(F.sel - F.top), 0.18f, EASE_OUT); sound_focus(); return FINDCARD_NONE; }
  if (k == to && (to == K_LEFT ? F.k.c == 0 : F.k.c >= (F.k.r < 4 ? 9 : 3))) { across(k); return FINDCARD_NONE; }
  char was[48]; snprintf(was, sizeof was, "%s", F.q); int r = osk_key(&F.k, k, F.q, 41); if (strcmp(was, F.q)) look(); if (r == 2) { if (k == K_BACK) return FINDCARD_CLOSE; across(k); } return FINDCARD_NONE; }
int findcard_ptr(float x, float y, int down) { if (!F.on) return FINDCARD_NONE; if (x < F.rx || x > F.rx + F.rw) return FINDCARD_NONE; int i = (int)floorf((y - F.ry) / RH); if (i < 0 || i >= VIS || F.top + i >= F.n) return FINDCARD_NONE; if (!F.side || F.sel != F.top + i) { F.side = 1; F.sel = F.top + i; tween_to(&F.y, (float)i, 0.18f, EASE_OUT); sound_focus(); } return down ? FINDCARD_GO : FINDCARD_NONE; }
void findcard_tick(float dt) { tween_tick(&F.a, dt); tween_tick(&F.y, dt); nudge_tick(&F.nudge, dt); osk_tick(&F.k, dt); }
static void clock_(double t, char *b, size_t c) { int s = (int)(t > 0 ? t : 0); if (s >= 3600) snprintf(b, c, "%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60); else snprintf(b, c, "%d:%02d", s / 60, s % 60); }
void findcard_draw(void) {
  float a = F.a.v; if (a <= 0.004f) return; int rtl = app_rtl(), al = rtl ? ALIGN_RIGHT : ALIGN_LEFT; const float PAD = 48; float x = SB_W / 2 - FW / 2, y = SB_H / 2 - FH / 2 + 26 * (1 - a), ex = rtl ? x + FW - PAD : x + PAD, kx = rtl ? x + FW - PAD - KX : x + PAD, rw = FW - 2 * PAD - KX - 44, rx = rtl ? x + PAD : x + FW - PAD - rw, rex = rtl ? rx + rw : rx;
  gfx_opacity_push(a); gfx_rect(0, 0, SB_W, SB_H, BLACK_A(120)); gfx_offset_push(nudge_x(&F.nudge), nudge_y(&F.nudge)); gfx_shadow(x, y + 18, FW, FH, 40, 60, BLACK_A(130)); gfx_rrect(x, y, FW, FH, 40, RGBA(18, 16, 28, 244)); gfx_ring(x, y, FW, FH, 40, 1, WHITE_A(36));
  text_draw(T("Find a line"), ex, y + 36, 42, 800, WHITE_A(255), -0.5f, KX, al); text_draw(T("A few words of what they say: the film goes there."), ex, y + 94, 24, 500, WHITE_A(170), 0, KX, al);
  float fy = y + 144; gfx_rrect(kx, fy, KX, 76, 20, WHITE_A(20)); gfx_ring(kx, fy, KX, 76, 20, 2, F.side ? WHITE_A(50) : ACC2 | 0xff000000u); float w = F.q[0] ? text_draw(F.q, rtl ? kx + KX - 26 : kx + 26, fy + (76 - text_line_height(32)) / 2, 32, 600, WHITE_A(255), 0, KX - 60, al) : 0; if (!F.side) gfx_rrect(rtl ? kx + KX - 30 - w : kx + 28 + w, fy + 20, 3, 36, 1.5f, ACC2 | 0xff000000u);
  gfx_opacity_push(F.side ? 0.45f : 1); osk_draw(&F.k, kx, fy + 76 + 28, KX); gfx_opacity_pop();
  float ry = y + 144; F.rx = rx; F.ry = ry; F.rw = rw;
  const char *note = F.what == FINDT_WAIT ? T("Reading the subtitles\xe2\x80\xa6") : F.what == FINDT_NO ? T("This film has no subtitles to search") : !F.n && strlen(F.q) > 1 ? T("Nobody says it, in these subtitles") : NULL;
  if (F.what == FINDT_PART) text_draw_wrapped(T("Only the part already loaded can be searched: these subtitles are inside the film."), rex, y + 46, rw, 2, 22, 500, WHITE_A(150), 0, ALIGN_START, 30);
  if (!F.n && note) text_draw_wrapped(note, rex, ry + 150, rw, 3, 30, 650, WHITE_A(200), 0, ALIGN_START, 42);
  if (F.n && F.side) lglass_accent(rx, ry + F.y.v * RH, rw, RH - 8, 20, 1);
  for (int i = 0; i < VIS && F.top + i < F.n; i++) { const FindHit *h = &F.h[F.top + i]; int f = F.side && F.top + i == F.sel; float iy = ry + i * RH; uint32_t c = f ? ACC_FG : WHITE_A(235); char t[16], s[260]; clock_(h->t, t, sizeof t); find_show(&F.t, h, s, sizeof s); if (!f) gfx_rrect(rx, iy, rw, RH - 8, 20, WHITE_A(12));
    text_draw(t, rtl ? rx + rw - 22 : rx + 22, iy + (RH - 8 - text_line_height(24)) / 2, 24, 700, f ? ACC_FG : ACC2 | 0xff000000u, 0, 0, al); float sx = rtl ? rx + rw - 142 : rx + 142, sw = rw - 142 - 22; int n = text_wrap_count(s, sw, 2, 25, 550, 0); text_draw_wrapped(s, sx, iy + (RH - 8 - n * 32) / 2, sw, 2, 25, 550, c, 0, ALIGN_START, 32); }
  if (F.n > VIS) { char b[40], n1[12], n2[12]; snprintf(n1, sizeof n1, "%d", F.sel + 1); snprintf(n2, sizeof n2, F.n >= FIND_HITS ? "%d+" : "%d", F.n); snprintf(b, sizeof b, "%s / %s", n1, n2); text_draw(b, rtl ? rx : rx + rw, ry + VIS * RH + 2, 22, 600, WHITE_A(150), 0, 0, rtl ? ALIGN_LEFT : ALIGN_RIGHT); }
  gfx_offset_pop(); gfx_opacity_pop(); }
