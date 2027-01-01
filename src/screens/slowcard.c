#include "screens/slowcard.h"
#include "core/app.h"
#include "core/i18n.h"
#include "core/keys.h"
#include "ui/btnrow.h"
#include "ui/gfx.h"
#include "ui/text.h"
#include "ui/widgets.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
static struct { int on; double at; char facts[160], meta[160]; Tween a; Nudge nudge; BtnRow b; } Q;
void slowcard_open(const char *facts, const char *meta, double now) { memset(&Q.b, 0, sizeof Q.b); Q.on = 1; Q.at = now; snprintf(Q.facts, sizeof Q.facts, "%s", facts); snprintf(Q.meta, sizeof Q.meta, "%s", meta); btnrow_add(&Q.b, T("Change source"), "p_src"); btnrow_add(&Q.b, T("Stay here"), NULL); tween_to(&Q.a, 1, 0.35f, EASE_CSS_EASE); }
void slowcard_close(void) { if (!Q.on) return; Q.on = 0; tween_to(&Q.a, 0, 0.2f, EASE_CSS_EASE); }
int slowcard_on(void) { return Q.on; }
int slowcard_key(int k, double now) {
  if (!Q.on) return SLOWCARD_NONE; if (k == K_BACK) return SLOWCARD_NO;
  if (k == K_OK) return now - Q.at < 0.9 ? SLOWCARD_NONE : Q.b.sel ? SLOWCARD_NO : SLOWCARD_YES; /* (an OK already on its way as the card came was the film's pause, not an answer) */
  if (k >= K_LEFT && k <= K_DOWN && !btnrow_key(&Q.b, k)) nudge_start(&Q.nudge, k); return SLOWCARD_NONE; }
int slowcard_ptr(float x, float y, int down) { if (!Q.on) return SLOWCARD_NONE; int i = btnrow_ptr(&Q.b, x, y); return i < 0 || !down ? SLOWCARD_NONE : i ? SLOWCARD_NO : SLOWCARD_YES; }
int slowcard_tick(float dt, double now) { tween_tick(&Q.a, dt); btnrow_tick(&Q.b, dt); nudge_tick(&Q.nudge, dt); return Q.on && now - Q.at >= SLOWCARD_WAIT ? SLOWCARD_LATER : SLOWCARD_NONE; }
void slowcard_draw(void) {
  float a = Q.a.v; if (a <= 0.004f) { Q.b.h = 0; return; } int rtl = app_rtl(), al = rtl ? ALIGN_RIGHT : ALIGN_LEFT; const float PAD = 40, B = 72; float W = fmaxf(700, btnrow_width(&Q.b) + 2 * PAD), tw = W - 2 * PAD;
  const char *why = T("Your connection is fine: it is the source that is slow. Another one can go on from this same moment."); int n = text_wrap_count(why, tw, 4, 25, 450, 0); float H = 36 + 54 + n * 35 + 22 + 84 + 30 + B + 36;
  float x = rtl ? 64 + -30 * (1 - a) : SB_W - 64 - W + 30 * (1 - a), y = SB_H - 72 - H, ex = rtl ? x + W - PAD : x + PAD, ty = y + 36;
  gfx_opacity_push(a); gfx_offset_push(nudge_x(&Q.nudge), nudge_y(&Q.nudge)); gfx_shadow(x, y + 14, W, H, 34, 50, BLACK_A(130)); gfx_rrect(x, y, W, H, 34, RGBA(18, 16, 28, 238)); gfx_rrect_v(x, y, W, H, 34, WHITE_A(18), WHITE_A(4)); gfx_ring(x, y, W, H, 34, 1, WHITE_A(36));
  text_draw(T("The film keeps stopping"), ex, ty, 34, 800, WHITE_A(255), -0.4f, tw, al); ty += 54; text_draw_wrapped(why, ex, ty, tw, 4, 25, 450, WHITE_A(195), 0, ALIGN_START, 35); ty += n * 35 + 22;
  gfx_rrect(x + PAD - 16, ty, tw + 32, 84, 20, WHITE_A(16)); text_draw(Q.facts, ex, ty + 9, 25, 700, WHITE_A(245), 0, tw, al); text_draw(Q.meta, ex, ty + 45, 22, 500, WHITE_A(170), 0, tw, al);
  float bw = btnrow_width(&Q.b); btnrow_draw(&Q.b, rtl ? x + W - PAD - bw : x + PAD, y + H - 36 - B, B, -1); gfx_offset_pop(); gfx_opacity_pop(); }
