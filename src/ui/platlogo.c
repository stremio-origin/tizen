/* see platlogo.h */
#include "ui/platlogo.h"
#include "core/anim.h"
#include "core/store.h"
#include "ui/gfx.h"
#include "ui/icon.h"
#include "ui/text.h"
#include <math.h>
#include <string.h>

/* mark: its sign; word: its name drawn as its owner does, with the sign in it from a0 to a1 of its width (0, 0: beside
   it); say: the name in our letters, beside the sign. Neither: the sign is the whole logo. mr, wr: width over height */
typedef struct { const char *name, *mark, *word, *say; float mr, wr, a0, a1; uint32_t bg, fg; } Logo;
static const Logo LOGO[] = {
  { "Netflix", "pl_nfx", "pl_nfx_w", NULL, 0.55f, 3.7f, 0, 0.138f, 0xff0c0c0eu, 0xffe50914u },
  { "Netflix Kids", "pl_nfx", NULL, "Kids", 0.55f, 0, 0, 0, 0xff0c0c0eu, 0xffe50914u },
  { "Prime Video", "pl_amp", NULL, NULL, 3.178f, 0, 0, 0, 0xff0a62d0u, 0xffffffffu },
  { "Disney+", "pl_dnp", NULL, NULL, 1.832f, 0, 0, 0, 0xff0d2f7cu, 0xffffffffu },
  { "Apple TV+", "pl_atp", NULL, NULL, 2.042f, 0, 0, 0, 0xff141417u, 0xffffffffu },
  { "HBO Max", "pl_hbm", "pl_hbm_w", NULL, 2.428f, 6.303f, 0, 0.385f, 0xff17121fu, 0xffffffffu },
  { "Paramount+", "pl_pmp", "pl_pmp_w", NULL, 1.23f, 4.341f, 0, 0, 0xff0a4fd0u, 0xffffffffu },
  { "Sky Go", "pl_sky", NULL, "Go", 1.633f, 0, 0, 0, 0xff15489eu, 0xffffffffu },
  { "SkyShowtime", "pl_sst", NULL, NULL, 4.325f, 0, 0, 0, 0xff45168cu, 0xffffffffu },
  { "Crunchyroll", "pl_cru", NULL, "Crunchyroll", 1, 0, 0, 0, 0xffe8660fu, 0xffffffffu },
  { "Hulu", "pl_hlu", NULL, NULL, 3.032f, 0, 0, 0, 0xff0e1512u, 0xff1ce783u },
  { "MUBI", "pl_mub", "pl_mub_w", NULL, 1.003f, 3.334f, 0.704f, 1, 0xff14328cu, 0xffffffffu },
  { "RaiPlay", "pl_rai", NULL, NULL, 2.347f, 0, 0, 0, 0xff0f3f8cu, 0xffffffffu },
  { "Mediaset Infinity", "pl_med", NULL, NULL, 2.192f, 0, 0, 0, 0xff4a24b4u, 0xffffffffu },
  { "TIMVISION", "pl_tim", NULL, NULL, 5.787f, 0, 0, 0, 0xff0c2f9cu, 0xffffffffu },
  { "Starz", "pl_sta", NULL, NULL, 4.324f, 0, 0, 0, 0xff083c46u, 0xffffffffu },
};
#define NLOGO ((int)(sizeof LOGO / sizeof *LOGO))
#define CAP 0.72f /* a capital's height, of the letters' size */
#define WT 800

static int mode_of(const char *v) { return !strcmp(v, "play") ? PLT_PLAY : !strcmp(v, "none") ? PLT_NONE : PLT_CORNER; }
int plat_tiles(void) { return mode_of(store_get("platTiles", "corner")); }
static Logo logo_of(const char *name, uint32_t tint) { for (int i = 0; i < NLOGO; i++) if (!strcmp(LOGO[i].name, name) && icon_exists(LOGO[i].mark)) return LOGO[i];
  Logo l; memset(&l, 0, sizeof l); l.name = l.say = name; l.bg = tint; l.fg = 0xffffffffu; return l; }
static const char *first_letter(const char *s, char *b) { int n = 1; while (n < 4 && ((unsigned char)s[n] & 0xc0) == 0x80) n++; memcpy(b, s, (size_t)n); b[n] = 0; return b; }
/* a picture r times as wide as high, h high, its middle at cx, cy (the icons are squares, the logo across the middle) */
static void pic(const char *icon, float r, float cx, float cy, float h, uint32_t c) { float s = r > 1 ? h * r : h; icon_draw(icon, cx - s / 2, cy - s / 2, s, c); }
static void words(const char *s, float x, float cy, int px, uint32_t c) { text_draw(s, x, cy - text_line_height(px) / 2.0f, px, WT, c, 0, 0, ALIGN_LEFT); }
static float mark_ratio(const Logo *l, int px) { char b[8]; return l->mark ? l->mr : text_width(first_letter(l->name, b), px, WT, 0) / (px * CAP); }
static void mark(const Logo *l, float cx, float cy, float h, uint32_t c) {
  if (l->mark) { pic(l->mark, l->mr, cx, cy, h, c); return; }
  char b[8]; int px = (int)(h / CAP + 0.5f); first_letter(l->name, b); words(b, cx - text_width(b, px, WT, 0) / 2, cy, px, c); }

void plat_corner(const char *name, uint32_t tint, float x, float y, float w, float h) {
  Logo l = logo_of(name, tint); float s = w > h ? w * 0.48f : w * 0.62f, sy = s * 85 / 135; /* (the cut's two sides, as pl_corner has them) */
  icon_draw("pl_corner", x, y, s + 5, WHITE_A(70)); icon_draw("pl_corner", x, y, s, l.bg | 0xff000000u);
  float pad = s * 0.08f, r = mark_ratio(&l, 48), mh = (0.92f - pad / s - pad / sy) / (r / s + 1 / sy); if (mh > sy * 0.52f) mh = sy * 0.52f; /* (the largest that clears the cut) */
  float cx = fmaxf(pad + mh * r / 2, s * 0.21f), low = sy * (0.94f - (cx + mh * r / 2) / s) - mh / 2, cy = fminf(fmaxf(pad + mh / 2, s * 0.21f), low); /* (a wide one: as low as the cut lets it) */
  mark(&l, x + cx, y + cy, mh, l.fg); }

static float span(float t, float a, float b, Ease e) { float k = (t - a) / (b - a); return k <= 0 ? 0 : k >= 1 ? 1 : ease_apply(e, k); }
static void showing(float x0, float x1, float y, float h) { gfx_clip_push(x0, y, x1 > x0 ? x1 - x0 : 0, h); }
void plat_play(const char *name, uint32_t tint, float x, float y, float w, float h, float r, float t, float a) {
  if (a <= 0.003f) return;
  Logo l = logo_of(name, tint); float cx = x + w / 2, cy = y + h / 2, W = w * 0.80f, H = h * (h > w ? 0.24f : 0.44f), at = a * span(t, 0, 0.10f, EASE_LINEAR);
  gfx_opacity_push(at);
  gfx_rrect_v(x, y, w, h, r, col_mix(l.bg, 0xffffffffu, 0.07f) | 0xff000000u, col_mix(l.bg, 0xff000000u, 0.40f) | 0xff000000u); gfx_ring(x, y, w, h, r, 1, WHITE_A(24));
  float in = span(t, 0.02f, 0.26f, EASE_OUT), mv = span(t, 0.36f, 0.60f, EASE_IN_OUT), op = span(t, 0.54f, 0.94f, EASE_IN_OUT); /* it comes, goes to its place, the name opens */
  if (l.mark && !l.word && !l.say) { /* one piece: it comes nearer as it is written, from its first letter */
    float lh = fminf(l.mr < 2.2f ? H * 1.35f : H, W / l.mr), lw = lh * l.mr, k = 1.10f - 0.10f * span(t, 0, 0.90f, EASE_OUT), p = span(t, 0.04f, 0.72f, EASE_IN_OUT);
    if (p < 1) showing(x, cx - lw * k / 2 + lw * k * p, y, h);
    gfx_scale_push(k, k, cx, cy); pic(l.mark, l.mr, cx, cy, lh, l.fg); gfx_scale_pop(); if (p < 1) gfx_clip_pop();
    gfx_opacity_pop(); return; }
  float mh, mx, x0, x1, ww = 0, wh = 0; int px = 0, beside = l.mark && !(l.a1 > 0); /* where the sign ends (mh high, its middle at mx), and the name */
  if (l.word && !beside) { wh = fminf(H, W / l.wr); ww = wh * l.wr; x0 = cx - ww / 2; mx = x0 + ww * (l.a0 + l.a1) / 2; mh = ww * (l.a1 - l.a0) / l.mr; }
  else { px = (int)(h > w ? w * 0.19f : h * 0.30f); float gap = px * 0.34f, need;
    for (;; px--) { wh = px * CAP; ww = l.word ? wh * 1.35f * l.wr : text_width(l.say, px, WT, 0); mh = beside ? wh * (l.say ? 1.32f : 2.0f) : wh; gap = px * 0.34f; need = ww + (beside ? mh * l.mr + gap : 0); if (need <= W || px <= 14) break; }
    float left = cx - need / 2; x0 = beside ? left + mh * l.mr + gap : left; mx = beside ? left + mh * l.mr / 2 : left + mh * mark_ratio(&l, px) / 2; }
  x1 = x0 + ww;
  if (op > 0) { float from = beside ? x0 : l.word ? x0 + ww * l.a0 : x0, to = beside ? x0 : l.word ? x0 + ww * l.a1 : mx + mh * mark_ratio(&l, px) / 2; /* (opening from where the sign stands) */
    if (op < 1) showing(from + (x0 - from) * op - 2 * op, to + (x1 - to) * op + 2 * op, y, h);
    if (l.word) pic(l.word, l.wr, x0 + ww / 2, cy, ww / l.wr, l.fg); else words(l.say, x0, cy, px, 0xffffffffu);
    if (op < 1) gfx_clip_pop(); }
  float big = fminf(h * (h > w ? 0.28f : 0.50f), w * 0.62f / mark_ratio(&l, 64)), k = 1 + (mh / big - 1) * mv, ma = beside ? in : in * (1 - span(t, 0.60f, 0.72f, EASE_LINEAR)); /* (in the name: the name's own takes its place) */
  if (ma > 0.003f && mv >= 1) mark(&l, mx, cy, mh, col_alpha(l.fg, ma)); /* (there: made sharp at this size) */
  else if (ma > 0.003f) { float s = k * (0.55f + 0.45f * in), c = cx + (mx - cx) * mv; gfx_opacity_push(ma); gfx_scale_push(s, s, c, cy); mark(&l, c, cy, big, l.fg); gfx_scale_pop(); gfx_opacity_pop(); }
  gfx_opacity_pop(); }

void plat_sample(const char *v, float x, float y, float w, float h, float t, float a) {
  const uint32_t tint = 0xffb00610u; int m = mode_of(v); gfx_opacity_push(a);
  gfx_rrect_v(x, y, w, h, 14, col_mix(tint, 0xffffffffu, 0.22f) | 0xff000000u, col_mix(tint, 0xff000000u, 0.62f) | 0xff000000u); gfx_ring(x, y, w, h, 14, 1, WHITE_A(24));
  text_draw("Netflix", x + 18, y + h - 14 - 31 * 1.2f, 31, WT, WHITE_A(250), -0.3f, 0, ALIGN_LEFT);
  if (m == PLT_CORNER) plat_corner("Netflix", tint, x, y, w, h);
  if (m == PLT_PLAY) { float k = t / (PLAT_PLAY_S * ANIM_SPEED); plat_play("Netflix", tint, x, y, w, h, 14, k < 0 ? 0 : k > 1 ? 1 : k, 1); }
  gfx_opacity_pop(); }
