#include "screens/epcard.h"
#include "core/hit.h"
#include "core/i18n.h"
#include "core/keys.h"
#include "core/store.h"
#include "ui/btnrow.h"
#include "ui/gfx.h"
#include "ui/icon.h"
#include "ui/img.h"
#include "ui/sound.h"
#include "ui/spoil.h"
#include "ui/text.h"
#include "ui/widgets.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CW 1180.0f
#define CH 560.0f
#define PAD 48.0f
#define SW 480.0f
#define SH 270.0f
static struct { int on, n, at, seen, zone; EpCand *l; char id[SB_ID]; void (*play)(const char *); Tween op, sw; Nudge nudge; BtnRow b; float tx, ty, tw; } C; /* zone: 0 the buttons, 1 the switch above them */
int ep_draw(const EpCand *l, int n, int seen, int last, unsigned r) {
  int m = 0, one = -1; for (int i = 0; i < n; i++) if (!seen || l[i].watched) { if (i != last) m++; else one = i; } if (!m) return one;
  int k = (int)(r % (unsigned)m); for (int i = 0; i < n; i++) if ((!seen || l[i].watched) && i != last && !k--) return i; return one; }
static void roll(void) { static unsigned s; s = s * 1103515245u + 12345u + SDL_GetTicks(); C.at = ep_draw(C.l, C.n, C.seen, C.at, (s >> 8) & 0xffffff); tween_set(&C.sw, 0); tween_to(&C.sw, 1, 0.28f, EASE_OUT); }
static int nseen(void) { int k = 0; for (int i = 0; i < C.n; i++) k += C.l[i].watched; return k; }
void epcard_open(const char *seriesId, EpCand *l, int n, void (*play)(const char *)) {
  free(C.l); C.l = l; C.n = n; C.at = -1; C.zone = 0; C.play = play; C.on = 1; snprintf(C.id, sizeof C.id, "%s", seriesId); C.seen = !strcmp(store_get("randSeen", "false"), "true") && nseen() > 0; roll();
  btnrow_clear(&C.b); btnrow_add(&C.b, T("Play"), "p_play"); btnrow_add(&C.b, T("Another one"), "dice"); app_overlay = &epScreen; tween_set(&C.op, 0); tween_to(&C.op, 1, 0.25f, EASE_CSS_EASE); }
static void close_(void) { if (!C.on) return; C.on = 0; if (app_overlay == &epScreen) app_overlay = NULL; tween_to(&C.op, 0, 0.18f, EASE_CSS_EASE); }
static void flip(void) { if (!nseen()) { toast(T("No episode of this series is watched yet"), 2400, NULL); return; } C.seen = !C.seen; store_set("randSeen", C.seen ? "true" : "false"); sound_play(SND_TOGGLE); if (C.at < 0 || (C.seen && !C.l[C.at].watched)) roll(); }
static void act(void) { if (C.zone) { flip(); return; } if (C.b.sel) { roll(); return; } if (C.at < 0) return; char v[SB_VID]; snprintf(v, sizeof v, "%s", C.l[C.at].vid); void (*p)(const char *) = C.play; close_(); if (p) p(v); }
static int key(int k) {
  if (!C.on) { if (app_overlay == &epScreen) app_overlay = NULL; return -1; } if (k == K_BACK || k == K_EXIT) { close_(); return 1; } if (k == K_OK) { act(); return 1; }
  if (k == K_UP && !C.zone) { C.zone = 1; sound_focus(); } else if (k == K_DOWN && C.zone) { C.zone = 0; sound_focus(); } else if (C.zone || !btnrow_key(&C.b, k)) nudge_start(&C.nudge, k); return 1; }
static void tick(float dt) { if (C.on && app_overlay != &epScreen) close_(); tween_tick(&C.op, dt); tween_tick(&C.sw, dt); btnrow_tick(&C.b, dt); nudge_tick(&C.nudge, dt); }
static void on_btn(int i, int b) { (void)b; C.zone = 0; if (i != C.b.sel) btnrow_ptr(&C.b, C.b.x[i] + 2, C.b.y + 2); }
static void on_sw(int i, int b) { (void)i; (void)b; C.zone = 1; }
static void draw(void) {
  float a = C.op.v; if (a <= 0.004f || !C.l) return; int rtl = app_rtl(), al = rtl ? ALIGN_RIGHT : ALIGN_LEFT; float x = SB_W / 2 - CW / 2, y = SB_H / 2 - CH / 2 + 26 * (1 - a); if (C.on) hit_shield(0, 0, SB_W, SB_H);
  gfx_opacity_push(a); gfx_rect(0, 0, SB_W, SB_H, BLACK_A(170)); gfx_offset_push(nudge_x(&C.nudge), nudge_y(&C.nudge)); gfx_shadow(x, y + 18, CW, CH, 40, 60, BLACK_A(130)); gfx_rrect(x, y, CW, CH, 40, RGBA(18, 16, 28, 246)); gfx_ring(x, y, CW, CH, 40, 1, WHITE_A(36));
  float ex = rtl ? x + CW - PAD : x + PAD; text_draw(T("Random episode"), ex, y + 36, 42, 800, WHITE_A(255), -0.5f, CW - 2 * PAD, al); float cy = y + 114, sx = rtl ? x + CW - PAD - SW : x + PAD, tx = rtl ? sx - 36 : sx + SW + 36, tw = CW - 2 * PAD - SW - 36;
  gfx_opacity_push(0.25f + 0.75f * C.sw.v);
  if (C.at >= 0) { const EpCand *e = &C.l[C.at]; int hid = spoil_hidden(C.id, e->vid, e->watched, NULL); GLuint t = e->still[0] && !hid ? img_get_shaped(e->still, (int)SW, (int)SH, 22, 1) : 0;
    if (hid && e->still[0] && spoil_blurable(e->still)) spoil_picture(e->still, sx, cy, SW, SH, 22); else if (t) ph_picture(t, sx, cy, SW, SH, 22, WHITE_A(255)); else ph_surface(sx, cy, SW, SH, 22);
    char ln[80]; if (e->s >= 0) snprintf(ln, sizeof ln, "S%d E%d", e->s, e->e); else snprintf(ln, sizeof ln, "E%d", e->e); text_draw(ln, tx, cy, 26, 700, ACC2 | 0xff000000u, 0.4f, tw, al);
    int nl = text_draw_wrapped(e->name[0] ? e->name : ln, tx, cy + 38, tw, 2, 36, 750, WHITE_A(255), -0.3f, ALIGN_START, 44); if (e->plot[0] && !(hid && spoil_mode() == 2)) text_draw_wrapped(e->plot, tx, cy + 38 + nl * 44 + 12, tw, 5 - (nl > 1), 24, 450, WHITE_A(200), 0, ALIGN_START, 33); }
  gfx_opacity_pop();
  /* the switch, under the picture's column on the buttons' line's far side */
  float bw = btnrow_width(&C.b), by = y + CH - 40 - 76; btnrow_draw(&C.b, rtl ? x + CW - PAD - bw : x + PAD, by, 76, -1);
  if (C.zone) for (int i = 0; i < C.b.n; i++) if (i == C.b.sel) gfx_rrect(C.b.x[i], by, C.b.w[i], 76, 38, RGBA(18, 16, 28, 150)); /* (the focus is on the switch: the pill steps back) */
  const char *sl = T("Only episodes already watched"); float lw = text_width(sl, 25, 650, 0), w = 28 + 62 + 16 + lw + 28, wx = rtl ? x + PAD : x + CW - PAD - w, wy = by - 6 - 0; int f = C.zone && C.on;
  gfx_rrect(wx, wy + 6, w, 76, 38, WHITE_A(f ? 44 : 16)); if (f) gfx_ring(wx, wy + 6, w, 76, 38, 3, ACC2 | 0xff000000u); float kx = rtl ? wx + w - 28 - 62 : wx + 28, ky = wy + 6 + 21; gfx_rrect(kx, ky, 62, 34, 17, C.seen ? ACC : WHITE_A(60)); gfx_circle(kx + (C.seen != rtl ? 45 : 17), ky + 17, 13, WHITE_A(255));
  text_draw(sl, rtl ? wx + 28 : kx + 62 + 16, wy + 6 + (76 - text_line_height(25)) / 2, 25, 650, WHITE_A(f ? 255 : 210), 0, 0, ALIGN_LEFT);
  if (C.on) { for (int i = 0; i < C.b.n; i++) hit_add(C.b.x[i], by, C.b.w[i], 76, on_btn, NULL, i, 0); hit_add(wx, wy + 6, w, 76, on_sw, NULL, 0, 0); }
  gfx_offset_pop(); gfx_opacity_pop(); }
Screen epScreen = { NULL, NULL, key, tick, draw, NULL, NULL, NULL, NULL };
