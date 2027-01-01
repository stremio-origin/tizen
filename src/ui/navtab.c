/* see navtab.h */
#include "ui/navtab.h"
#include "core/anim.h"
#include "core/store.h"
#include "ui/gfx.h"
#include "ui/icon.h"
#include "ui/text.h"
#include <math.h>
#include <string.h>
#define PAD 40.0f     /* each side of a tab */
#define PAD_MIN 18.0f
#define IN 12.0f      /* the icon from its word */
static const char *const ICON[NAVTAB_N] = { "tab_disc", "tab_home", "tab_lib" }; /* (NAV_DISC to NAV_LIB, core/app.h) */
static Tween ic, wd; static int known; /* how much of the icon, of the word */
int navtab_tick(float dt) {
  const char *v = store_get("topBar", "words"); int icons = !strcmp(v, "icons"), both = !strcmp(v, "both"); float i = icons || both, w = !icons;
  if (!known) { known = 1; tween_set(&ic, i); tween_set(&wd, w); return 1; }
  if (ic.to != i) tween_to(&ic, i, 0.26f, EASE_CSS_EASE);
  if (wd.to != w) tween_to(&wd, w, 0.26f, EASE_CSS_EASE);
  int moving = ic.on || wd.on; tween_tick(&ic, dt); tween_tick(&wd, dt); return moving; }
static float k_ic(void) { return known ? ic.v : 0; }
static float k_wd(void) { return known ? wd.v : 1; }
static float inner(const char *label, int bold) { return k_ic() * NAVTAB_IC + k_ic() * k_wd() * IN + k_wd() * text_width(label, NAVTAB_PX, bold ? 700 : 400, 0); }
void navtab_layout(const char *const label[NAVTAB_N], const int bold[NAVTAB_N], float room, int rtl, float x[NAVTAB_N], float w[NAVTAB_N]) {
  float tot = (NAVTAB_N - 1) * NAVTAB_GAP, pad = PAD;
  for (int i = 0; i < NAVTAB_N; i++) { w[i] = inner(label[i], bold[i]); tot += w[i]; }
  if (tot + 2 * PAD * NAVTAB_N > room) pad = fmaxf(PAD_MIN, (room - tot) / (2 * NAVTAB_N));
  float at = SB_W / 2 - (tot + 2 * pad * NAVTAB_N) / 2;
  for (int p = 0; p < NAVTAB_N; p++) { int i = rtl ? NAVTAB_N - 1 - p : p; w[i] += 2 * pad; x[i] = at; at += w[i] + NAVTAB_GAP; } }
void navtab_draw(int i, const char *label, float x, float w, int rtl, float bold) {
  float ki = k_ic(), kw = k_wd(), cx = x + w / 2, tcx = cx, icx = cx;
  if (ki > 0.001f && kw > 0.001f) { /* the two together stand in the middle, the icon first */
    float tw = text_width(label, NAVTAB_PX, bold > 0.5f ? 700 : 400, 0) * kw, iw = NAVTAB_IC * ki, all = iw + IN * ki * kw + tw, d = rtl ? -1 : 1;
    icx = cx - d * (all / 2 - iw / 2); tcx = cx + d * (all / 2 - tw / 2); }
  if (ki > 0.001f) icon_draw(ICON[i], icx - NAVTAB_IC / 2, 50 - NAVTAB_IC / 2, NAVTAB_IC, WHITE_A((int)((184 + 71 * bold) * ki * ki)));
  float ty = 50 - text_line_height(NAVTAB_PX) / 2.0f, a = kw * kw; if (a <= 0.001f) return;
  if (bold < 0.999f) text_draw(label, tcx, ty, NAVTAB_PX, 400, WHITE_A((int)(184 * (1 - bold) * a)), 0, 0, ALIGN_CENTER);
  if (bold > 0.001f) text_draw(label, tcx, ty, NAVTAB_PX, 700, WHITE_A((int)(255 * bold * a)), 0, 0, ALIGN_CENTER); }
