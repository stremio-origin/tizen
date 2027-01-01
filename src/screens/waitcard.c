#include "screens/waitcard.h"
#include "core/hit.h"
#include "core/i18n.h"
#include "core/keys.h"
#include "core/profiles.h"
#include "screens/homeedit.h"
#include "screens/player.h"
#include "screens/saver.h"
#include "screens/welcome.h"
#include "screens/whos.h"
#include "ui/gfx.h"
#include "ui/glass.h"
#include "ui/icon.h"
#include "ui/img.h"
#include "ui/sound.h"
#include "ui/text.h"
#include "ui/widgets.h"
#include <stdio.h>
#include <string.h>
#define CW 1180.0f
#define PAD 52.0f
#define PW 296.0f
#define PH 444.0f
#define BH 76.0f
#define CALM 2.0f  /* seconds with no key pressed before it comes up */
#define GUARD 0.6  /* an OK meant for the page under it, pressed just as it came up */
enum { B_NOW, B_LATER, NB };
static struct { int on, sel, ask; double at; Item it, next; char who[40]; Tween op; Nudge nudge; } W;

void waitcard_ask(const Item *film) { W.next = *film; W.ask = 1; snprintf(W.who, sizeof W.who, "%s", profiles_active()); }
int waitcard_busy(void) { return W.on || W.ask; }
void waitcard_open(const Item *film) {
  W.it = *film; W.ask = 0; W.on = 1; W.sel = B_NOW; W.at = app_now(); app_overlay = &waitScreen;
  tween_set(&W.op, 0); tween_to(&W.op, 1, 0.3f, EASE_CSS_EASE); fprintf(stderr, "[watchfor] the card\n"); }
void waitcard_tick(void) {
  if (!W.ask) return;
  if (strcmp(W.who, profiles_active())) { W.ask = 0; return; } /* (waited for by someone else: it is in the row on their Home) */
  if (!app_splash_done || SCR == SCR_LOGIN || SCR == SCR_SEARCH || app_overlay || player_open() || whos_is_open() || welcome_is_open() || saver_on() || homeedit_on() || app_idle() < CALM) return;
  Item it = W.next; waitcard_open(&it); }
static void close_(void) { if (!W.on) return; W.on = 0; if (app_overlay == &waitScreen) app_overlay = NULL; tween_to(&W.op, 0, 0.18f, EASE_CSS_EASE); }
static void act(void) {
  int now = W.sel == B_NOW; Item it = W.it; close_(); if (!now) return;
  DetailParams p; memset(&p, 0, sizeof p); p.it = it; app_go(SCR_DETAIL, &p, 0); /* (its page first: the player closes onto it) */
  player_choose_best(it.type, it.id, it.id); }
static int key(int k) {
  if (!W.on) { if (app_overlay == &waitScreen) app_overlay = NULL; return -1; }
  if (k == K_BACK || k == K_EXIT) { close_(); return 1; }
  if (k == K_OK) { if (app_now() - W.at >= GUARD) act(); return 1; }
  int to = k == K_RIGHT ? W.sel + 1 : k == K_LEFT ? W.sel - 1 : -1;
  if (to < 0 || to >= NB) nudge_start(&W.nudge, k); else { W.sel = to; sound_focus(); }
  return 1; }
static void tick(float dt) { if (W.on && app_overlay != &waitScreen) close_(); tween_tick(&W.op, dt); nudge_tick(&W.nudge, dt); }
static void on_btn(int i, int b) { (void)b; W.sel = i; }
static void draw(void) {
  float a = W.op.v; if (a <= 0.004f) return; if (W.on) hit_shield(0, 0, SB_W, SB_H);
  int rtl = app_rtl(), al = rtl ? ALIGN_RIGHT : ALIGN_LEFT; const Item *it = &W.it;
  float H = PH + 2 * PAD, x = SB_W / 2 - CW / 2, y = SB_H / 2 - H / 2 + 26 * (1 - a), px = rtl ? x + CW - PAD - PW : x + PAD, py = y + PAD;
  float tw = CW - 2 * PAD - PW - 44, tx = rtl ? px - 44 : px + PW + 44; /* the words' reading side */
  gfx_opacity_push(a); gfx_rect(0, 0, SB_W, SB_H, BLACK_A(185)); gfx_offset_push(nudge_x(&W.nudge), nudge_y(&W.nudge));
  gfx_shadow(x, y + 18, CW, H, 40, 60, BLACK_A(130)); gfx_rrect(x, y, CW, H, 40, RGBA(18, 16, 28, 246)); gfx_ring(x, y, CW, H, 40, 1, WHITE_A(36));
  { char u[512]; sb_poster_of(it, u, sizeof u); GLuint t = u[0] && !img_shaped_failed(u, (int)PW, (int)PH, 22, 1) ? img_get_shaped(u, (int)PW, (int)PH, 22, 1) : 0; ph_picture(t, px, py, PW, PH, 22, WHITE_A(255)); }
  float ty = py + 4; text_draw(T("Now you can watch it"), tx, ty, 28, 700, ACC3, 0, tw, al); ty += 50;
  int n = text_wrap_count(it->name, tw, 2, 46, 800, -0.6f); text_draw_wrapped(it->name, tx, ty, tw, 2, 46, 800, WHITE_A(255), -0.6f, ALIGN_START, 54); ty += n * 54 + 8;
  if (it->metaLine[0]) { text_draw(it->metaLine, tx, ty, 26, 600, WHITE_A(170), 0, tw, al); ty += 46; }
  text_draw_wrapped(T("There is a good source for it. If you choose Later, you will find it on Home."), tx, ty, tw, 3, 27, 500, WHITE_A(205), 0, ALIGN_START, 37);
  static const char *const LB[NB] = { "Watch now", "Later" }; float bx = tx, by = py + PH - BH;
  for (int i = 0; i < NB; i++) { const char *lb = T(LB[i]); float ic = i == B_NOW ? 42 : 0, lw = text_width(lb, 28, 700, 0), w = lw + ic + 72, x0 = rtl ? bx - w : bx; int f = i == W.sel; uint32_t c = f ? ACC_FG : WHITE_A(235);
    if (f) lglass_accent(x0, by, w, BH, BH / 2, 1); else gfx_rrect(x0, by, w, BH, BH / 2, WHITE_A(30));
    if (ic) icon_draw("play", rtl ? x0 + w - 32 - 30 : x0 + 32, by + BH / 2 - 15, 30, c);
    text_draw(lb, rtl ? x0 + w - 36 - ic : x0 + 36 + ic, by + (BH - text_line_height(28)) / 2, 28, 700, c, 0, 0, al);
    if (W.on) hit_add(x0, by, w, BH, on_btn, NULL, i, 0);
    bx += (rtl ? -1 : 1) * (w + 18); }
  gfx_offset_pop(); gfx_opacity_pop(); }
Screen waitScreen = { NULL, NULL, key, tick, draw, NULL, NULL, NULL, NULL };
