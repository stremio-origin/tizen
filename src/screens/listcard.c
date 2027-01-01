#include "screens/listcard.h"
#include "core/hit.h"
#include "core/i18n.h"
#include "core/keys.h"
#include "core/lists.h"
#include "core/profiles.h"
#include "ui/gfx.h"
#include "ui/glass.h"
#include "ui/icon.h"
#include "ui/osk.h"
#include "ui/sound.h"
#include "ui/text.h"
#include "ui/widgets.h"
#include <stdio.h>
#include <string.h>
#define CW 940.0f
#define PAD 50.0f
#define RH 74.0f
#define NPRE 5
static const char *const PRE[NPRE] = { "To watch together", "Christmas", "With the kids", "For later", "Favorites" };
static struct { int on, stage, f, bin, sure, changed; Item it; char name[48]; Osk k; Tween op, y; Nudge nudge; } C; /* stage: 0 the lists, 1 a new one's name, 2 typing it; bin: the focus on the line's bin; sure: it was pressed once */
static int all_on(void) { return profiles_count() > 1 || lists_count(LISTS_ALL) > 0; } /* everyone's list, above the person's own: with more than one profile */
static int own_n(void) { return lists_n() + all_on(); }
static int li(int i) { return all_on() ? i ? i - 1 : LISTS_ALL : i; } /* a line's list */
static const char *lname(int l) { return l == LISTS_ALL ? T(LISTS_ALL_NAME) : lists_name(l); }
static int rows(void) { return C.stage == 0 ? own_n() + (lists_n() < LISTS_MAX) : C.stage == 1 ? NPRE + 1 : 0; }
static void stage(int s) { C.stage = s; C.f = C.bin = C.sure = 0; tween_set(&C.y, 0); if (s == 2) { C.name[0] = 0; memset(&C.k, 0, sizeof C.k); osk_open(&C.k); C.k.shift = 1; } }
void listcard_open(const Item *it) { C.it = *it; C.on = 1; C.changed = 0; stage(own_n() ? 0 : 1); app_overlay = &listScreen; tween_set(&C.op, 0); tween_to(&C.op, 1, 0.25f, EASE_CSS_EASE); }
static void close_(void) { if (!C.on) return; C.on = 0; if (app_overlay == &listScreen) app_overlay = NULL; tween_to(&C.op, 0, 0.18f, EASE_CSS_EASE); if (C.changed) app_refresh_boards(); }
static void made(const char *name) { int i = lists_new(name); if (i < 0) return; if (!lists_has(i, C.it.id)) lists_toggle(i, &C.it); C.changed = 1; sound_play(SND_TOGGLE); toast(T1("Added to {list}", "list", lists_name(i)), 2200, NULL); close_(); }
static void act(void) {
  if (C.stage == 1) { if (C.f < NPRE) made(T(PRE[C.f])); else stage(2); return; } int n = own_n(); if (C.f >= n) { stage(1); return; }
  if (C.bin) { if (!C.sure) { C.sure = 1; return; } lists_delete(li(C.f)); C.changed = 1; sound_play(SND_TOGGLE); C.bin = C.sure = 0; if (C.f >= rows()) C.f = rows() - 1; if (!own_n()) stage(1); return; }
  lists_toggle(li(C.f), &C.it); C.changed = 1; sound_play(SND_TOGGLE); }
static int key(int k) {
  if (!C.on) { if (app_overlay == &listScreen) app_overlay = NULL; return -1; } if (k == K_EXIT) { close_(); return 1; }
  if (C.stage == 2) { int r = osk_key(&C.k, k, C.name, 41); if (r == 2) { if (k == K_OK && C.name[0]) made(C.name); else if (k == K_BACK) stage(1); } return 1; }
  if (k == K_BACK) { if (C.stage == 1 && own_n()) stage(0); else close_(); return 1; } if (k == K_OK) { act(); return 1; }
  int f0 = C.f, b0 = C.bin, m = k; /* (right to left: the key comes mirrored already) */ if (k == K_DOWN && C.f + 1 < rows()) C.f++; else if (k == K_UP && C.f > 0) C.f--; else if (m == K_RIGHT && !C.stage && C.f < own_n() && li(C.f) != LISTS_ALL) C.bin = 1; else if (m == K_LEFT) C.bin = 0;
  if (C.f >= own_n() || C.stage || li(C.f) == LISTS_ALL) C.bin = 0; if (C.f != f0 || C.bin != b0) { C.sure = 0; sound_focus(); } else nudge_start(&C.nudge, k); return 1; }
static void tick(float dt) { if (C.on && app_overlay != &listScreen) close_(); tween_tick(&C.op, dt); tween_to(&C.y, (float)C.f, 0.18f, EASE_OUT); tween_tick(&C.y, dt); nudge_tick(&C.nudge, dt); if (C.stage == 2) osk_tick(&C.k, dt); }
static void on_row(int i, int b) { C.f = i; if (C.bin != b) C.sure = 0; C.bin = b; }
static void draw(void) {
  float a = C.op.v; if (a <= 0.004f) return; int rtl = app_rtl(), al = rtl ? ALIGN_RIGHT : ALIGN_LEFT, n = rows(); float W = CW, H = C.stage == 2 ? 190 + 76 + 30 + osk_height() + 46 : 172 + n * (RH + 8) + 40, x = SB_W / 2 - W / 2, y = SB_H / 2 - H / 2 + 26 * (1 - a), ex = rtl ? x + W - PAD : x + PAD, tw = W - 2 * PAD;
  if (C.on) hit_shield(0, 0, SB_W, SB_H); gfx_opacity_push(a); gfx_rect(0, 0, SB_W, SB_H, BLACK_A(170)); gfx_offset_push(nudge_x(&C.nudge), nudge_y(&C.nudge)); gfx_shadow(x, y + 18, W, H, 40, 60, BLACK_A(130)); gfx_rrect(x, y, W, H, 40, RGBA(18, 16, 28, 246)); gfx_ring(x, y, W, H, 40, 1, WHITE_A(36));
  text_draw(T(C.stage ? "New list" : "Add to a list"), ex, y + 38, 42, 800, WHITE_A(255), -0.5f, tw, al); text_draw(C.stage == 2 ? T("Its name, as you want it on Home") : C.it.name, ex, y + 98, 26, 500, WHITE_A(170), 0, tw, al);
  if (C.stage == 2) { float fy = y + 156; gfx_rrect(x + PAD, fy, tw, 76, 20, WHITE_A(20)); gfx_ring(x + PAD, fy, tw, 76, 20, 2, ACC2 | 0xff000000u); float w = C.name[0] ? text_draw(C.name, rtl ? x + W - PAD - 26 : x + PAD + 26, fy + (76 - text_line_height(32)) / 2, 32, 600, WHITE_A(255), 0, tw - 60, al) : 0; gfx_rrect(rtl ? x + W - PAD - 30 - w : x + PAD + 28 + w, fy + 20, 3, 36, 1.5f, ACC2 | 0xff000000u);
    osk_draw(&C.k, x + (W - 832) / 2, fy + 76 + 30, 832); gfx_offset_pop(); gfx_opacity_pop(); return; }
  float y0 = y + 156, bx = rtl ? x + PAD - 14 : x + W - PAD + 14 - RH, rx = x + PAD - 14, rw = tw + 28; int nl = own_n();
  { int hasBin = !C.stage && C.f < nl && li(C.f) != LISTS_ALL; float fx = rx, fw = rw; if (hasBin) { fw = rw - RH - 10; if (rtl) fx = rx + RH + 10; } if (hasBin && C.bin) { const char *s = T("Delete it?"); fw = C.sure ? text_width(s, 25, 700, 0) + 48 : RH; fx = rtl ? bx : bx + RH - fw; } lglass_accent(fx, y0 + C.y.v * (RH + 8), fw, RH, 22, 1); }
  for (int i = 0; i < n; i++) { float ry = y0 + i * (RH + 8), ty = ry + (RH - text_line_height(29)) / 2; int f = i == C.f, own = !C.stage && i < nl, l = own ? li(i) : -1, bin = own && l != LISTS_ALL, mf = f && !C.bin; uint32_t c = mf ? ACC_FG : WHITE_A(235); const char *lb = own ? lname(l) : C.stage ? (i < NPRE ? T(PRE[i]) : T("Another name…")) : T("New list");
    const char *ic = own ? (lists_has(l, C.it.id) ? "check" : NULL) : C.stage && i == NPRE ? "kbd" : "plus"; float ix = rtl ? x + W - PAD - 34 : x + PAD; if (ic) icon_draw(ic, ix, ry + RH / 2 - 17, 34, c); else gfx_ring(ix + 3, ry + RH / 2 - 14, 28, 28, 14, 2, col_alpha(c, 0.6f));
    float cw = 0; int ask = f && C.bin && C.sure; if (own && !ask) { char b[16]; snprintf(b, sizeof b, "%d", lists_count(l)); cw = text_width(b, 25, 600, 0); text_draw(b, rtl ? x + PAD + (bin ? RH + 14 : 10) : x + W - PAD - (bin ? RH + 14 : 10), ry + (RH - text_line_height(25)) / 2, 25, 600, col_alpha(c, 0.7f), 0, 0, rtl ? ALIGN_LEFT : ALIGN_RIGHT); }
    text_draw(lb, rtl ? ix - 20 : ix + 54, ty, 29, 650, c, 0, tw - 54 - (own ? RH + 40 + cw : 0) - (ask ? 180 : 0), al);
    if (bin) { uint32_t bc = f && C.bin ? ACC_FG : WHITE_A(f ? 200 : 90); if (ask) { const char *s = T("Delete it?"); float w = text_width(s, 25, 700, 0) + 48; text_draw(s, (rtl ? bx : bx + RH - w) + w / 2, ry + (RH - text_line_height(25)) / 2, 25, 700, bc, 0, 0, ALIGN_CENTER); } else icon_draw("close", bx + RH / 2 - 15, ry + RH / 2 - 15, 30, bc); }
    if (C.on) { hit_add(bin && rtl ? rx + RH + 10 : rx, ry, bin ? rw - RH - 10 : rw, RH, on_row, NULL, i, 0); if (bin) hit_add(bx, ry, RH, RH, on_row, NULL, i, 1); } }
  gfx_offset_pop(); gfx_opacity_pop(); }
Screen listScreen = { NULL, NULL, key, tick, draw, NULL, NULL, NULL, NULL };
