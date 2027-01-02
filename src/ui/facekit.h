/* What the profiles' faces are painted with (ui/face.c the characters, ui/objface.c the objects): the few shapes, colours
   and levels of detail both share. For those two files alone: each has its own brush (where it paints, how large). */
#ifndef SB_FACEKIT_H
#define SB_FACEKIT_H
#include "ui/gfx.h"
#include <math.h>

/* ---- drawing in disc units, as an illustrator paints: every form is laid down in its local colour with a gradient to a
   cooler, deeper tone (shadows shift in hue, they are not just darker), then soft patches of paint over it: a warm light
   from the upper left, a cool bounce at the lower right, a shade where parts meet (ear bases, under a muzzle, round an
   eye), markings with soft edges, blush. Forms that make one silhouette (a head, its cheek fluff, its tufts) are drawn
   as a group: all their edges first, a little larger and in a deep tone of their own colour, then all their fills, so
   the group has one continuous inked line and no seams inside. Shapes only (one shader, one batch): circles, rounded
   boxes and soft boxes. Three levels of detail by size (LV): a small face keeps its forms and drops its texture. ---- */
static float CX, CY, R, INK, KM = 1; static int LV, PASS = 2; /* LV 2: d >= 260, 1: 150..260, 0: smaller. PASS 0: a group's edges, else fills */
#define INKED for (PASS = 0; PASS < 2; PASS++)
#define PI 3.14159265f
#define DARK 0xff35232Eu
#define WHITE 0xffFFFFFFu
#define SHADE 0xff3A2150u /* the colour of a shade: a deep violet, never black */
static inline float U(float u) { return CX + u * R; }
static inline float V(float v) { return CY + v * R; }
static inline uint32_t fade(uint32_t c, float k) { return col_alpha(c, k); }
static inline uint32_t mul(uint32_t c, float r, float g, float b) { return (c & 0xff000000u) | ((uint32_t)(((c >> 16) & 255) * r) << 16) | ((uint32_t)(((c >> 8) & 255) * g) << 8) | (uint32_t)((c & 255) * b); }
static inline uint32_t lit(uint32_t c, float k) { float r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255; /* towards a warm light: it keeps its hue (a brown turns golden, not milky) */
  return (c & 0xff000000u) | ((uint32_t)(r + (255 - r) * k) << 16) | ((uint32_t)(g + (255 - g) * k * 0.86f) << 8) | (uint32_t)(b + (255 - b) * k * 0.6f); }
static inline uint32_t shd(uint32_t c, float k) { return col_mix(c, mul(c, 0.58f, 0.40f, 0.62f), k); } /* towards its own cool shadow */
static inline uint32_t ink(uint32_t c) { return mul(c, 0.56f, 0.42f, 0.50f); }                         /* the edge: a deep tone of the colour */
/* the group's paint: a gradient down the whole group (v0..v1), so its pieces join without a seam */
static uint32_t GT, GB, GI; static float G0, G1;
#define FLAT 0.42f /* how much of the painted shading stays: a touch of Android's flat design (1 = fully painted) */
static inline uint32_t pop(uint32_t c) { float r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255, m = (r + g + b) / 3; r = m + (r - m) * 1.18f; g = m + (g - m) * 1.18f; b = m + (b - m) * 1.18f; /* a little more colour, a little more light */
  r = r * 1.06f + 6; g = g * 1.06f + 6; b = b * 1.06f + 6; return (c & 0xff000000u) | ((uint32_t)(r > 255 ? 255 : r < 0 ? 0 : r) << 16) | ((uint32_t)(g > 255 ? 255 : g < 0 ? 0 : g) << 8) | (uint32_t)(b > 255 ? 255 : b < 0 ? 0 : b); }
static inline void grad(float v0, float v1, uint32_t top, uint32_t bot) { G0 = v0; G1 = v1; GT = pop(top); GB = pop(col_mix(top, bot, FLAT)); GI = ink(col_mix(top, bot, 0.5f)); }
static inline void paint(float v0, float v1, uint32_t c) { grad(v0, v1, c, shd(c, 0.55f)); }
static inline uint32_t gcol(float v) { float t = (v - G0) / (G1 - G0); return col_mix(GT, GB, t < 0 ? 0 : t > 1 ? 1 : t); }
/* a piece of the group: a rounded box, half sizes rx ry, corner rad (< 0: as round as it goes) */
static inline void P(float u, float v, float rx, float ry, float rad) {
  if (rad < 0 || rad > fminf(rx, ry)) rad = fminf(rx, ry);
  if (PASS == 0) { gfx_rrect(U(u - rx - INK), V(v - ry - INK), 2 * (rx + INK) * R, 2 * (ry + INK) * R, (rad + INK) * R, GI); return; }
  gfx_rrect_v(U(u - rx), V(v - ry), 2 * rx * R, 2 * ry * R, rad * R, gcol(v - ry), gcol(v + ry)); }
/* a cone (ears, horns, tufts, beaks): circles from r0 to r1, spaced by their own size so its edge is smooth to the tip */
static inline void K(float u0, float v0, float u1, float v1, float r0, float r1) {
  float L = hypotf(u1 - u0, v1 - v0), k = KM * (LV == 2 ? 0.55f : LV == 1 ? 0.68f : 0.88f), t = 0; int n = 0; if (L < 0.001f) L = 0.001f;
  for (;;) { float r = r0 + (r1 - r0) * t, u = u0 + (u1 - u0) * t, v = v0 + (v1 - v0) * t;
    if (PASS == 0) gfx_circle(U(u), V(v), (r + INK) * R, GI); else gfx_circle(U(u), V(v), r * R, gcol(v));
    if (t >= 1 || ++n >= 12) break; t += k * fmaxf(r, 0.012f) / L; if (t > 1) t = 1; } }
/* flat paint over the forms (never in a group's edge pass) */
static inline void F(float u, float v, float rx, float ry, float rad, uint32_t c) { if (rad < 0 || rad > fminf(rx, ry)) rad = fminf(rx, ry); gfx_rrect(U(u - rx), V(v - ry), 2 * rx * R, 2 * ry * R, rad * R, c); }
static inline void G(float u, float v, float rx, float ry, float rad, uint32_t t, uint32_t b) { if (rad < 0 || rad > fminf(rx, ry)) rad = fminf(rx, ry); gfx_rrect_v(U(u - rx), V(v - ry), 2 * rx * R, 2 * ry * R, rad * R, t, b); }
/* a soft patch reaching rx ry at most: f 1 = all soft (a breath of colour), small f = a painted edge */
static inline void S(float u, float v, float rx, float ry, float f, uint32_t c) { float b = f * fminf(rx, ry) * 0.5f, w = (rx - b) * 2 * R, h = (ry - b) * 2 * R; gfx_shadow(U(u) - w / 2, V(v) - h / 2, w, h, fminf(w, h) / 2, b * R, c); }
static inline void arc(float u, float v, float rad, float a0, float a1, float th, uint32_t c) { /* a line along an arc: dots close enough to read as a stroke */
  int n = (int)ceilf(fabsf(a1 - a0) * rad / (th * (LV == 2 ? 1.0f : LV == 1 ? 1.4f : 2.0f))); if (n < 2) n = 2; if (n > 14) n = 14;
  for (int i = 0; i <= n; i++) { float a = a0 + (a1 - a0) * i / (float)n; gfx_circle(U(u + cosf(a) * rad), V(v + sinf(a) * rad), th * R, c); } }
static inline float TH(float th) { return fmaxf(th, 1.1f / R); } /* a line never thinner than it can be seen */
/* a form's lit side, laid over its shaded base a little up and to the left: the base stays as a soft shadow along the
   lower right and a deeper rim all round, as paint goes on in two tones (h, k: half sizes; rad as P) */
static inline void lift(float u, float v, float rx, float ry, float rad, uint32_t c) { const float d = 0.05f, b = 0.032f; if (rad < 0 || rad > fminf(rx, ry)) rad = fminf(rx, ry);
  float w = (rx - d) * 2 * R, h = (ry - d) * 2 * R; gfx_shadow(U(u - 0.014f) - w / 2, V(v - 0.024f) - h / 2, w, h, fmaxf(rad - d, 0.01f) * R, b * R, c); }
/* the light on a head (its box: centre, half sizes): warm, from the upper left */
static inline void light(float u, float v, float hw, float hh, uint32_t c) { S(u - 0.22f * hw, v - 0.42f * hh, 0.60f * hw, 0.42f * hh, 1, fade(lit(c, 0.5f), 0.6f * FLAT)); }
static inline void ao(float u, float v, float rx, float ry, float a) { S(u, v, rx, ry, 1, fade(SHADE, a * FLAT)); } /* a shade where parts meet */
#endif
