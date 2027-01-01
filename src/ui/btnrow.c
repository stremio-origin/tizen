#include "ui/btnrow.h"
#include "core/app.h"
#include "core/keys.h"
#include "ui/gfx.h"
#include "ui/glass.h"
#include "ui/icon.h"
#include "ui/sound.h"
#include "ui/text.h"
#include "ui/widgets.h"
#include <stdio.h>
#include <string.h>
#define GAP 18.0f
void btnrow_clear(BtnRow *b) { memset(b, 0, sizeof *b); }
void btnrow_add(BtnRow *b, const char *label, const char *icon) { if (b->n >= BTNROW_MAX) return; int i = b->n++; snprintf(b->lb[i], sizeof b->lb[i], "%s", label); b->ic[i] = icon; b->w[i] = text_width(b->lb[i], 28, 700, 0) + (icon ? 114 : 72); }
void btnrow_red(BtnRow *b, int i) { if (i >= 0 && i < b->n) b->red[i] = 1; }
#define RED 0xffd6303fu
static void pick(BtnRow *b, int i) { if (i == b->sel) return; b->sel = i; sound_focus(); tween_to(&b->r, (float)i, 0.2f, EASE_OUT); }
int btnrow_key(BtnRow *b, int k) { int to = b->sel + (k == K_RIGHT ? 1 : k == K_LEFT ? -1 : 0); if (to == b->sel || to < 0 || to >= b->n) return 0; pick(b, to); return 1; }
int btnrow_ptr(BtnRow *b, float x, float y) { if (b->h <= 0 || y < b->y || y > b->y + b->h) return -1; for (int i = 0; i < b->n; i++) if (x >= b->x[i] && x <= b->x[i] + b->w[i]) { pick(b, i); return i; } return -1; }
void btnrow_tick(BtnRow *b, float dt) { tween_tick(&b->r, dt); }
float btnrow_width(const BtnRow *b) { float w = 0; for (int i = 0; i < b->n; i++) w += b->w[i] + (i ? GAP : 0); return w; }
void btnrow_draw(BtnRow *b, float x, float y, float h, float fill) {
  if (!b->n) return; int rtl = app_rtl(); float at = rtl ? x + btnrow_width(b) : x; b->y = y; b->h = h;
  for (int i = 0; i < b->n; i++) { if (rtl) at -= b->w[i]; b->x[i] = at; at += rtl ? -GAP : b->w[i] + GAP; gfx_rrect(b->x[i], y, b->w[i], h, h / 2, b->red[i] ? col_alpha(RED, 0.5f) : WHITE_A(22)); }
  float k = b->r.v < 0 ? 0 : b->r.v > b->n - 1 ? (float)(b->n - 1) : b->r.v; int i0 = (int)k, i1 = i0 + 1 < b->n ? i0 + 1 : i0; float f = k - i0, px = b->x[i0] + (b->x[i1] - b->x[i0]) * f, pw = b->w[i0] + (b->w[i1] - b->w[i0]) * f;
  float rk = b->red[i0] + (b->red[i1] - b->red[i0]) * f; /* (the one in focus turning red as it glides onto a red one) */
  if (rk < 0.998f) lglass_accent(px, y, pw, h, h / 2, 1);
  if (rk > 0.002f) { gfx_rrect(px, y, pw, h, h / 2, col_alpha(RED, rk)); gfx_ring(px, y, pw, h, h / 2, 2, WHITE_A((int)(150 * rk))); }
  if (fill > 0.002f) { float sw = b->w[0] * (fill > 1 ? 1 : fill); gfx_clip_push(rtl ? b->x[0] + b->w[0] - sw : b->x[0], y, sw, h); gfx_rrect(b->x[0], y, b->w[0], h, h / 2, WHITE_A(64)); gfx_clip_pop(); }
  for (int i = 0; i < b->n; i++) { uint32_t c = (int)(k + 0.5f) == i && !b->red[i] ? ACC_FG : WHITE_A(240); float tx = b->x[i] + b->w[i] / 2;
    if (b->ic[i]) { float ix = rtl ? b->x[i] + b->w[i] - 36 - 30 : b->x[i] + 36; icon_draw(b->ic[i], ix, y + h / 2 - 15, 30, c); tx += rtl ? -21 : 21; }
    text_draw(b->lb[i], tx, y + (h - text_line_height(28)) / 2, 28, 700, c, 0, 0, ALIGN_CENTER); } }
