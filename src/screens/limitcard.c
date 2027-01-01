#include "screens/limitcard.h"
#include "core/hit.h"
#include "core/i18n.h"
#include "core/kidstime.h"
#include "core/keys.h"
#include "core/profiles.h"
#include "core/stremio.h"
#include "screens/whos.h"
#include "ui/btnrow.h"
#include "ui/gfx.h"
#include "ui/icon.h"
#include "ui/sound.h"
#include "ui/text.h"
#include "ui/widgets.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
enum { LB_MORE, LB_OK };
static struct { int on; char day[40]; Tween op; Nudge nudge; BtnRow b; } L;
void limitcard_open(int m) { memset(&L.b, 0, sizeof L.b); sb_fmt_runtime(m, L.day, sizeof L.day); L.on = 1; char n[8]; snprintf(n, sizeof n, "%d", KT_MORE); btnrow_add(&L.b, T1("{n} more minutes", "n", n), "pf_lock"); btnrow_red(&L.b, LB_MORE); btnrow_add(&L.b, T("All right"), "check"); L.b.sel = LB_OK; tween_set(&L.b.r, LB_OK); /* (an OK pressed without looking asks for nothing) */ app_overlay = &limitScreen; tween_set(&L.op, 0); tween_to(&L.op, 1, 0.3f, EASE_CSS_EASE); }
static void close_(void) { if (!L.on) return; L.on = 0; if (app_overlay == &limitScreen) app_overlay = NULL; tween_to(&L.op, 0, 0.18f, EASE_CSS_EASE); }
static void more(void) { kidstime_more(profiles_active(), time(NULL), KT_MORE); char n[8]; snprintf(n, sizeof n, "%d", KT_MORE); sound_play(SND_TOGGLE); toast(T1("{n} more minutes, for today", "n", n), 3000, NULL); }
static void act(void) { int i = L.b.sel; close_(); if (i != LB_MORE) return; if (profiles_locked(PROF_MAIN)) whos_lock_then(PROF_MAIN, more); else toast(T("The main profile needs a lock first: without it anyone could add time"), 5000, NULL); }
static int key(int k) { if (!L.on) { if (app_overlay == &limitScreen) app_overlay = NULL; return -1; } if (k == K_BACK || k == K_EXIT) { close_(); return 1; } if (k == K_OK) { act(); return 1; } if (!btnrow_key(&L.b, k)) nudge_start(&L.nudge, k); return 1; }
static void tick(float dt) { if (L.on && app_overlay != &limitScreen) close_(); tween_tick(&L.op, dt); btnrow_tick(&L.b, dt); nudge_tick(&L.nudge, dt); }
static void on_btn(int i, int b) { (void)b; if (i != L.b.sel) { L.b.sel = i; tween_to(&L.b.r, (float)i, 0.2f, EASE_OUT); } }
/* a clock's hand: from the middle, len long, at turn (0 up, clockwise) */
static void hand(float cx, float cy, float len, float turn) { float a = turn * 6.2831853f, dx = sinf(a), dy = -cosf(a); for (float d = 0; d <= len; d += 1.5f) gfx_circle(cx + dx * d, cy + dy * d, 2, WHITE_A(255)); }
/* the clock: its time runs on and on (a turn of the long hand in 4 s, the short one a twelfth of it) over a disc that breathes */
static void clock_draw(float cx, float cy) { double t = app_now(); float m = (float)fmod(t / 4, 12), br = 0.5f - 0.5f * cosf((float)fmod(t / 2, 1) * 6.2831853f);
  gfx_circle(cx, cy, 48 + 5 * br, col_alpha(ACC | 0xff000000u, 0.14f)); gfx_circle(cx, cy, 48, col_alpha(ACC | 0xff000000u, 0.3f)); gfx_ring(cx - 29, cy - 29, 58, 58, 29, 4, WHITE_A(255)); hand(cx, cy, 12, m / 12); hand(cx, cy, 19, m - floorf(m)); }
static void draw(void) {
  float a = L.op.v; if (a <= 0.004f) return; if (L.on) hit_shield(0, 0, SB_W, SB_H); const float PAD = 64, B = 76; float bw = btnrow_width(&L.b), W = fmaxf(880, bw + 2 * PAD), tw = W - 2 * PAD; const char *s = T1("Today\xe2\x80\x99s {time} of films and series are over. Tomorrow there is as much again.", "time", L.day); int n = text_wrap_count(s, tw, 4, 30, 500, 0); float H = 56 + 96 + 24 + 62 + n * 42 + 40 + B + 56, x = SB_W / 2 - W / 2, y = SB_H / 2 - H / 2 + 26 * (1 - a), cx = SB_W / 2, ty = y + 56;
  gfx_opacity_push(a); gfx_rect(0, 0, SB_W, SB_H, BLACK_A(185)); gfx_offset_push(nudge_x(&L.nudge), nudge_y(&L.nudge)); gfx_shadow(x, y + 18, W, H, 40, 60, BLACK_A(130)); gfx_rrect(x, y, W, H, 40, RGBA(18, 16, 28, 246)); gfx_ring(x, y, W, H, 40, 1, WHITE_A(36));
  clock_draw(cx, ty + 48); ty += 96 + 24;
  text_draw(T("That\xe2\x80\x99s all for today"), cx, ty, 44, 800, WHITE_A(255), -0.5f, tw, ALIGN_CENTER); ty += 62; text_draw_wrapped(s, cx, ty, tw, 4, 30, 500, WHITE_A(200), 0, ALIGN_CENTER, 42);
  btnrow_draw(&L.b, cx - bw / 2, y + H - 56 - B, B, -1); if (L.on) for (int i = 0; i < L.b.n; i++) hit_add(L.b.x[i], L.b.y, L.b.w[i], B, on_btn, NULL, i, 0);
  gfx_offset_pop(); gfx_opacity_pop(); }
Screen limitScreen = { NULL, NULL, key, tick, draw, NULL, NULL, NULL, NULL };
