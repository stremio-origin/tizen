#include "screens/recap.h"
#include "core/app.h"
#include "core/i18n.h"
#include "core/keys.h"
#include "core/store.h"
#include "ui/btnrow.h"
#include "ui/gfx.h"
#include "ui/text.h"
#include "ui/widgets.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static struct { int on, held; double at, len, now; char ep[320], plot[1200], stop[160]; Tween a; Nudge nudge; BtnRow b; } Q; /* held: a key was pressed, it no longer goes on by itself */
int recap_days(void) { int n = atoi(store_get("recapAfter", RECAP_DEF)); return n < 0 || n > 365 ? atoi(RECAP_DEF) : n; }
int recap_due(double last, double now) { int d = recap_days(); return d > 0 && last > 0 && now - last >= d * 86400.0; }
double recap_back(double last, double now) {
  if (!strcmp(store_get("resumeBack", "true"), "false")) return 0; if (last <= 0 || now < last) return 5; double h = (now - last) / 3600; return h < 0.05 ? 0 : h < 24 ? 5 : h < 24 * 7 ? 10 : 20; }
void recap_open(const char *ep, const char *plot, const char *stopped, double now) {
  memset(&Q.b, 0, sizeof Q.b); Q.on = 1; Q.held = 0; Q.at = Q.now = now; snprintf(Q.ep, sizeof Q.ep, "%s", ep); snprintf(Q.plot, sizeof Q.plot, "%s", plot); snprintf(Q.stop, sizeof Q.stop, "%s", stopped ? stopped : "");
  int w = 0; for (const char *p = Q.plot; *p; p++) w += *p == ' '; Q.len = 10 + w / 2.6; if (Q.len > 45) Q.len = 45; if (Q.len < 15) Q.len = 15; /* (the time to read it, unhurried) */
  btnrow_add(&Q.b, T("Continue"), "p_play"); if (Q.stop[0]) btnrow_add(&Q.b, T("Play from the beginning"), "restart"); tween_to(&Q.a, 1, 0.35f, EASE_CSS_EASE); fprintf(stderr, "[recap] shown for %.0f s\n", Q.len); }
void recap_close(void) { if (!Q.on) return; Q.on = 0; tween_to(&Q.a, 0, 0.2f, EASE_CSS_EASE); }
int recap_on(void) { return Q.on; }
int recap_key(int k) {
  if (!Q.on) return RECAP_NONE; if (k == K_STOP || k == K_EXIT) return RECAP_CLOSE; if (k == K_OK) return Q.b.sel ? RECAP_START : RECAP_GO;
  if (k == K_BACK || k == K_PLAY || k == K_PLAYPAUSE) return RECAP_GO; Q.held = 1; if (k >= K_LEFT && k <= K_DOWN && !btnrow_key(&Q.b, k)) nudge_start(&Q.nudge, k); return RECAP_NONE; }
int recap_ptr(float x, float y, int down) { if (!Q.on) return RECAP_NONE; int i = btnrow_ptr(&Q.b, x, y); if (i < 0 || !down) return RECAP_NONE; return i ? RECAP_START : RECAP_GO; }
int recap_tick(float dt, double now) { Q.now = now; tween_tick(&Q.a, dt); btnrow_tick(&Q.b, dt); nudge_tick(&Q.nudge, dt); return Q.on && !Q.held && now - Q.at >= Q.len ? RECAP_GO : RECAP_NONE; }
void recap_draw(void) {
  float a = Q.a.v; if (a <= 0.004f) { Q.b.h = 0; return; } int rtl = app_rtl(), al = rtl ? ALIGN_RIGHT : ALIGN_LEFT; const float W = 1240, PAD = 64, B = 80, LH = 42; float tw = W - 2 * PAD;
  int n = text_wrap_count(Q.plot, tw, 9, 30, 450, 0); float H = 48 + 64 + 52 + n * LH + (Q.stop[0] ? 58 : 0) + 34 + B + 48, x = SB_W / 2 - W / 2, y = SB_H / 2 - H / 2 + 26 * (1 - a), ex = rtl ? x + W - PAD : x + PAD, ty = y + 48;
  gfx_opacity_push(a); gfx_rect(0, 0, SB_W, SB_H, BLACK_A(165)); gfx_offset_push(nudge_x(&Q.nudge), nudge_y(&Q.nudge));
  gfx_shadow(x, y + 18, W, H, 40, 60, BLACK_A(130)); gfx_rrect(x, y, W, H, 40, RGBA(18, 16, 28, 240)); gfx_rrect_v(x, y, W, H, 40, WHITE_A(18), WHITE_A(4)); gfx_ring(x, y, W, H, 40, 1, WHITE_A(36));
  text_draw(T("Where were we?"), ex, ty, 46, 800, WHITE_A(255), -0.6f, tw, al); ty += 68; text_draw(Q.ep, ex, ty, 28, 650, col_alpha(ACC2 | 0xff000000u, 1), 0, tw, al); ty += 48;
  text_draw_wrapped(Q.plot, ex, ty, tw, 9, 30, 450, WHITE_A(225), 0, ALIGN_START, LH); ty += n * LH;
  if (Q.stop[0]) { text_draw(Q.stop, ex, ty + 18, 26, 550, WHITE_A(165), 0, tw, al); ty += 58; }
  float bw = btnrow_width(&Q.b); btnrow_draw(&Q.b, rtl ? x + W - PAD - bw : x + PAD, y + H - 48 - B, B, Q.on && !Q.held ? (float)((Q.now - Q.at) / Q.len) : -1);
  gfx_offset_pop(); gfx_opacity_pop(); }
