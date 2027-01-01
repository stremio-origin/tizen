#include "screens/yearcard.h"
#include "core/hit.h"
#include "core/i18n.h"
#include "core/keys.h"
#include "core/yearlog.h"
#include "ui/gfx.h"
#include "ui/sound.h"
#include "ui/text.h"
#include "ui/widgets.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#define YW 1560.0f
#define YH 850.0f
#define PAD 64.0f
static struct { int on, year, last, any; YearSum s; Tween op, in; Nudge nudge; } Y;
static void load(int y) { Y.year = y; Y.any = yearlog_sum(y, &Y.s); tween_set(&Y.in, 0); tween_to(&Y.in, 1, 0.6f, EASE_OUT); }
void yearcard_open(void) { time_t t = time(NULL); struct tm m; localtime_r(&t, &m); Y.last = m.tm_year + 1900; Y.on = 1; load(Y.last); app_overlay = &yearScreen; tween_set(&Y.op, 0); tween_to(&Y.op, 1, 0.3f, EASE_CSS_EASE); }
static void close_(void) { if (!Y.on) return; Y.on = 0; if (app_overlay == &yearScreen) app_overlay = NULL; tween_to(&Y.op, 0, 0.18f, EASE_CSS_EASE); }
static int key(int k) { if (!Y.on) { if (app_overlay == &yearScreen) app_overlay = NULL; return -1; } if (k == K_BACK || k == K_EXIT || k == K_OK) { close_(); return 1; } int m = k, y = Y.year + (m == K_RIGHT ? 1 : m == K_LEFT ? -1 : 0); YearSum s; if (y != Y.year && y <= Y.last && (y == Y.last || yearlog_sum(y, &s))) { load(y); sound_focus(); } else nudge_start(&Y.nudge, k); return 1; }
static void tick(float dt) { if (Y.on && app_overlay != &yearScreen) close_(); tween_tick(&Y.op, dt); tween_tick(&Y.in, dt); nudge_tick(&Y.nudge, dt); }
static void hours(double s, char *b, size_t c) { char n[16]; if (s < 3600) { snprintf(n, sizeof n, "%d", (int)(s / 60)); snprintf(b, c, "%s", T1("{n} min", "n", n)); } else { snprintf(n, sizeof n, "%d", (int)(s / 3600 + 0.5)); snprintf(b, c, "%s", T1("{n} h", "n", n)); } }
static void column(const char *t, const YearTop *l, int n, float x, float y, float w, int genre) { /* names with a bar as long as their time */
  int rtl = app_rtl(), al = rtl ? ALIGN_RIGHT : ALIGN_LEFT; float ex = rtl ? x + w : x; text_draw(t, ex, y, 23, 650, WHITE_A(150), 0, w, al); if (!n) text_draw("\xe2\x80\x93", ex, y + 42, 27, 600, WHITE_A(120), 0, w, al);
  for (int i = 0; i < n; i++) { float iy = y + 42 + i * 58, bw = fmaxf(8, w * (float)(l[i].s / l[0].s) * Y.in.v); text_draw(genre ? T(l[i].name) : l[i].name, ex, iy, 27, 650, WHITE_A(240), 0, w, al); gfx_rrect(rtl ? x + w - bw : x, iy + 40, bw, 6, 3, i ? col_alpha(ACC2 | 0xff000000u, 0.55f) : ACC2 | 0xff000000u); } }
static void draw(void) {
  float a = Y.op.v; if (a <= 0.004f) return; if (Y.on) hit_shield(0, 0, SB_W, SB_H); int rtl = app_rtl(), al = rtl ? ALIGN_RIGHT : ALIGN_LEFT; float x = SB_W / 2 - YW / 2, y = SB_H / 2 - YH / 2 + 26 * (1 - a), ex = rtl ? x + YW - PAD : x + PAD, tw = YW - 2 * PAD; char b[120], n[24]; const YearSum *s = &Y.s;
  gfx_opacity_push(a); gfx_rect(0, 0, SB_W, SB_H, BLACK_A(185)); gfx_offset_push(nudge_x(&Y.nudge), nudge_y(&Y.nudge)); gfx_shadow(x, y + 18, YW, YH, 44, 60, BLACK_A(130)); gfx_rrect(x, y, YW, YH, 44, RGBA(18, 16, 28, 248)); gfx_rrect_v(x, y, YW, YH * 0.5f, 44, col_alpha(ACC | 0xff000000u, 0.22f), col_alpha(ACC | 0xff000000u, 0)); gfx_ring(x, y, YW, YH, 44, 1, WHITE_A(36));
  snprintf(n, sizeof n, "%d", Y.year); text_draw(T1("Your {year}", "year", n), ex, y + 46, 54, 800, WHITE_A(255), -0.8f, tw * 0.6f, al);
  if (!Y.any) { text_draw_wrapped(T("Nothing yet: from now on the app keeps count of what you watch on this TV, for this profile."), ex, y + 300, tw, 3, 34, 600, WHITE_A(210), 0, ALIGN_START, 48); gfx_offset_pop(); gfx_opacity_pop(); return; }
  if (s->from) { struct tm m; time_t f = s->from; localtime_r(&f, &m); if (m.tm_yday > 7) { char d[24]; snprintf(d, sizeof d, "%d/%d/%d", m.tm_mday, m.tm_mon + 1, m.tm_year + 1900); text_draw(T1("Counted since {d}", "d", d), rtl ? x + PAD : x + YW - PAD, y + 70, 23, 500, WHITE_A(150), 0, tw * 0.4f, rtl ? ALIGN_LEFT : ALIGN_RIGHT); } }
  /* four figures */
  char v[4][32]; hours(s->secs * (0.3 + 0.7 * Y.in.v), v[0], sizeof v[0]); snprintf(v[1], 32, "%d", s->films); snprintf(v[2], 32, "%d", s->eps); snprintf(v[3], 32, "%d", s->series); const char *cp[4] = { T("Time watched"), T("Films"), T("Episodes"), T("Series finished") }; float cw = tw / 4;
  for (int i = 0; i < 4; i++) { float cx = rtl ? x + YW - PAD - i * cw : x + PAD + i * cw; text_draw(v[i], cx, y + 138, 66, 800, i ? WHITE_A(255) : ACC2 | 0xff000000u, -1, cw - 20, al); text_draw(cp[i], cx, y + 226, 24, 600, WHITE_A(165), 0, cw - 20, al); }
  /* the months */
  double most = 1; for (int i = 0; i < 12; i++) if (s->month[i] > most) most = s->month[i]; float by = y + 420, bh = 110, mw = tw / 12;
  for (int i = 0; i < 12; i++) { float mx = rtl ? x + YW - PAD - (i + 1) * mw : x + PAD + i * mw, h = (float)(s->month[i] / most) * bh * Y.in.v; gfx_rrect(mx + 8, by - fmaxf(h, 4), mw - 16, fmaxf(h, 4), fminf(10, fmaxf(h, 4) / 2), s->month[i] > 0 ? (s->month[i] >= most ? ACC2 | 0xff000000u : col_alpha(ACC2 | 0xff000000u, 0.5f)) : WHITE_A(24)); snprintf(b, sizeof b, "%d", i + 1); text_draw(b, mx + mw / 2, by + 8, 21, 600, WHITE_A(140), 0, 0, ALIGN_CENTER); }
  float gw = (tw - 2 * 56) / 3, gy = y + 492; for (int i = 0; i < 3; i++) { float gx = rtl ? x + YW - PAD - gw - i * (gw + 56) : x + PAD + i * (gw + 56); if (!i) column(T("Genres"), s->g, s->ng > 4 ? 4 : s->ng, gx, gy, gw, 1); else if (i == 1) column(T("Faces you saw most"), s->a, s->na > 4 ? 4 : s->na, gx, gy, gw, 0); else column(T("Where the time went"), s->t, s->nt, gx, gy, gw, 0); }
  { YearSum o; if (yearlog_sum(Y.year - 1, &o)) { snprintf(n, sizeof n, "%d", Y.year - 1); key_hint(rtl ? x + PAD : x + YW - PAD, y + YH - 40, rtl ? K_RIGHT : K_LEFT, n, WHITE_A(170), !rtl); } }
  gfx_offset_pop(); gfx_opacity_pop(); }
Screen yearScreen = { NULL, NULL, key, tick, draw, NULL, NULL, NULL, NULL };
