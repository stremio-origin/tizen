#include "screens/still.h"
#include "core/app.h"
#include "core/i18n.h"
#include "core/keys.h"
#include "core/store.h"
#include "ui/gfx.h"
#include "ui/glass.h"
#include "ui/icon.h"
#include "ui/sound.h"
#include "ui/text.h"
#include "ui/widgets.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int ended; static double seenInput = -1e9; /* finished since the last key; the key that count belongs to */
static struct { int on, sel; double at; char name[256], ep[64]; Tween a, r; Nudge nudge; float x[2], w[2], y, h; } Q;

int still_limit(void) { int n = atoi(store_get("stillAsk", STILL_DEF)); return n < 0 || n > 12 ? atoi(STILL_DEF) : n; }
int still_ask(double now, double lastInput) { (void)now;
  if (fabs(lastInput - seenInput) > 1) { ended = 0; seenInput = lastInput; } /* (a key since the last time: from here again) */
  int lim = still_limit(); ended++; return lim > 0 && ended >= lim; }
void still_open(const char *name, const char *ep, double now) { Q.on = 1; Q.sel = 0; Q.at = now; snprintf(Q.name, sizeof Q.name, "%s", name ? name : ""); snprintf(Q.ep, sizeof Q.ep, "%s", ep ? ep : ""); tween_set(&Q.r, 0); tween_to(&Q.a, 1, 0.35f, EASE_CSS_EASE); fprintf(stderr, "[still] asking after %d episodes\n", ended); }
void still_close(void) { ended = 0; if (!Q.on) return; Q.on = 0; tween_to(&Q.a, 0, 0.2f, EASE_CSS_EASE); }
int still_on(void) { return Q.on; }
static void pick(int i) { if (i == Q.sel) return; Q.sel = i; sound_focus(); tween_to(&Q.r, (float)i, 0.2f, EASE_OUT); }
int still_key(int k) {
  if (!Q.on) return STILL_NONE;
  if (k == K_BACK || k == K_STOP || k == K_EXIT) return STILL_STOP;
  if (k == K_PLAY || k == K_PLAYPAUSE) return STILL_GO;
  if (k == K_OK) return Q.sel ? STILL_STOP : STILL_GO;
  if (k == K_LEFT || k == K_RIGHT) { int to = k == K_RIGHT; if (to == Q.sel) nudge_start(&Q.nudge, k); else pick(to); }
  else if (k == K_UP || k == K_DOWN) nudge_start(&Q.nudge, k);
  return STILL_NONE; }
int still_ptr(float x, float y, int down) { if (!Q.on || Q.h <= 0 || y < Q.y || y > Q.y + Q.h) return STILL_NONE;
  for (int i = 0; i < 2; i++) if (x >= Q.x[i] && x <= Q.x[i] + Q.w[i]) { pick(i); return down ? i ? STILL_STOP : STILL_GO : STILL_NONE; } return STILL_NONE; }
int still_tick(float dt, double now) { tween_tick(&Q.a, dt); tween_tick(&Q.r, dt); nudge_tick(&Q.nudge, dt); return Q.on && now - Q.at >= STILL_WAIT ? STILL_STOP : STILL_NONE; }
/* the picture dimmed; in the middle the question, what is held, and the two answers, the accent gliding between them */
void still_draw(void) {
  float a = Q.a.v; if (a <= 0.004f) { Q.h = 0; return; } int rtl = app_rtl();
  const float H = 330, B = 80, PAD = 64, GAP = 20; const char *q = T("Are you still watching?"), *lb[2] = { T("Continue"), T("Stop here") };
  float bw[2]; for (int i = 0; i < 2; i++) bw[i] = text_width(lb[i], 28, 700, 0) + (i ? 72 : 114);
  float w = fmaxf(text_width(q, 46, 800, -0.6f), bw[0] + GAP + bw[1]) + 2 * PAD; if (w < 760) w = 760; if (w > SB_W - 160) w = SB_W - 160;
  float x = SB_W / 2 - w / 2, y = SB_H / 2 - H / 2 + 26 * (1 - a);
  gfx_opacity_push(a); gfx_rect(0, 0, SB_W, SB_H, BLACK_A(150)); gfx_offset_push(nudge_x(&Q.nudge), nudge_y(&Q.nudge));
  gfx_shadow(x, y + 18, w, H, 40, 60, BLACK_A(130)); gfx_rrect(x, y, w, H, 40, RGBA(18, 16, 28, 236)); gfx_rrect_v(x, y, w, H, 40, WHITE_A(18), WHITE_A(4)); gfx_ring(x, y, w, H, 40, 1, WHITE_A(36));
  text_draw(q, SB_W / 2, y + 44, 46, 800, WHITE_A(255), -0.6f, w - 2 * PAD, ALIGN_CENTER);
  { char s[360]; snprintf(s, sizeof s, "%s%s%s", Q.name, Q.name[0] && Q.ep[0] ? "  \xc2\xb7  " : "", Q.ep); text_draw(s, SB_W / 2, y + 122, 28, 500, WHITE_A(180), 0, w - 2 * PAD, ALIGN_CENTER); }
  float tw = bw[0] + GAP + bw[1], l = SB_W / 2 - tw / 2, by = y + H - 48 - B; Q.y = by; Q.h = B;
  Q.x[0] = rtl ? l + bw[1] + GAP : l; Q.x[1] = rtl ? l : l + bw[0] + GAP; Q.w[0] = bw[0]; Q.w[1] = bw[1];
  for (int i = 0; i < 2; i++) gfx_rrect(Q.x[i], by, bw[i], B, B / 2, WHITE_A(22));
  float k = Q.r.v < 0 ? 0 : Q.r.v > 1 ? 1 : Q.r.v; lglass_accent(Q.x[0] + (Q.x[1] - Q.x[0]) * k, by, bw[0] + (bw[1] - bw[0]) * k, B, B / 2, 1);
  for (int i = 0; i < 2; i++) { uint32_t c = (k >= 0.5f) == i ? ACC_FG : WHITE_A(240); float tx = Q.x[i] + bw[i] / 2;
    if (!i) { float in = 114 - 42, ix = rtl ? Q.x[0] + bw[0] - in / 2 - 30 : Q.x[0] + in / 2; icon_draw("p_play", ix, by + B / 2 - 15, 30, c); tx += rtl ? -21 : 21; } /* (the mark first, then its word: the two centred together) */
    text_draw(lb[i], tx, by + (B - text_line_height(28)) / 2, 28, 700, c, 0, 0, ALIGN_CENTER); }
  gfx_offset_pop(); gfx_opacity_pop(); }
