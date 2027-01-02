/* The profiles' objects (see face.h): 16 things drawn live with the characters' own brush (ui/facekit.h): circles,
   rounded boxes and soft boxes only, 13 to 85 shapes for a small one, 15 to 125 for a large one. All drawn here for this
   app: no brand, no logo, nobody's design. Coordinates are in the disc's radius (u right, v down, -1..1); each stays
   inside its disc, and has an edge that shows on a light disc and on a dark one. */
#include "ui/face.h"
#include "ui/facekit.h"

static void hoop(float u, float v, float rad, float th, uint32_t c) { gfx_ring(U(u - rad), V(v - rad), 2 * rad * R, 2 * rad * R, rad * R, th * R, c); } /* a ring, th thick inwards from rad */
static void bow(float u, float v, float rad, float a0, float a1, float th, uint32_t c) { /* a stroke along an arc, as long as it needs (arc stops at 14 dots) */
  int n = (int)ceilf(fabsf(a1 - a0) * rad / (th * (LV == 2 ? 0.5f : LV == 1 ? 0.8f : 1.1f))); if (n < 2) n = 2; if (n > 48) n = 48;
  for (int i = 0; i <= n; i++) { float a = a0 + (a1 - a0) * i / (float)n; gfx_circle(U(u + cosf(a) * rad), V(v + sinf(a) * rad), th * R, c); } }
static void hand(float u, float v, float a, float len, float th, uint32_t c) { /* a straight stroke at any angle, from (u, v) */
  int n = (int)ceilf(len / (th * (LV == 2 ? 0.55f : LV == 1 ? 0.8f : 1.2f))); if (n < 1) n = 1; if (n > 20) n = 20;
  for (int i = 0; i <= n; i++) gfx_circle(U(u + cosf(a) * len * i / (float)n), V(v + sinf(a) * len * i / (float)n), th * R, c); }
static void shine(float u, float v, float rx, float ry, float k) { F(u, v, rx, ry, -1, fade(WHITE, k)); } /* a crisp light on something glossy */
static float hop(float t, float every, float len) { float x = fmodf(t, every); return x < len ? sinf(x / len * PI) : 0; } /* 0, and now and then up to 1 and back */
static void die(float u, float v, float h, uint32_t c, uint32_t dot, int n) { /* a die, its side showing under it and at its right; n: the number it shows (3 or 5) */
  S(u + 0.04f, v + 0.11f, h + 0.1f, h + 0.08f, 0.5f, fade(SHADE, 0.16f));
  INKED { paint(v - h, v + h + 0.1f, shd(c, 0.5f)); P(u + 0.03f, v + 0.04f, h, h, 0.1f); grad(v - h, v + h, c, shd(c, 0.3f)); P(u - 0.01f, v - 0.01f, h, h, 0.1f); }
  if (LV) S(u - 0.1f, v - 0.14f, h * 0.7f, h * 0.5f, 1, fade(WHITE, 0.35f));
  float d = h * 0.52f, r = h * (LV ? 0.17f : 0.2f); u -= 0.01f; v -= 0.01f;
  if (n & 1) F(u, v, r, r, -1, dot);
  if (n > 1) { F(u - d, v - d, r, r, -1, dot); F(u + d, v + d, r, r, -1, dot); }
  if (n > 3) { F(u + d, v - d, r, r, -1, dot); F(u - d, v + d, r, r, -1, dot); } }

static void object(int obj, float t, float ph) {
  float sway = sinf(t * 1.3f + ph);
  static const float FOOT[FACE_OBJECTS] = { 0, -1, 0, 0, 0.55f, 0, 0.64f, 0.58f, 0.66f, 0.61f, 0.58f, 0.65f, 0, 0.61f, -1, 0.65f }; /* a soft shadow: where it stands, or (0) behind the whole of it; -1 none here */
  if (obj >= 0 && obj < FACE_OBJECTS && FOOT[obj] > 0) S(0, FOOT[obj], 0.56f, 0.17f, 1, fade(SHADE, 0.26f)); else if (obj >= 0 && obj < FACE_OBJECTS && !FOOT[obj]) S(0, 0.12f, 0.68f, 0.66f, 0.45f, fade(SHADE, 0.14f));
  switch (obj) {
    case 0: { /* the 8 ball: it rolls a little, its number with it */
      float x = 0.07f * sway, y = -0.05f + 0.03f * sinf(t * 0.9f + ph), k = LV ? 1 : 1.15f; const uint32_t n = 0xff17141F;
      INKED { grad(-0.6f, 0.6f, 0xff25222Eu, 0xff020204u); GI = 0xff8F89ABu; P(0, 0, 0.61f, 0.61f, -1); }
      S(-0.12f, -0.24f, 0.44f, 0.36f, 1, fade(0xff9C94C4u, 0.38f)); if (LV) S(0.14f, 0.28f, 0.3f, 0.3f, 1, fade(0xff8C7CD0u, 0.3f));
      G(x, y, 0.3f * k, 0.3f * k, -1, WHITE, 0xffDDD6EAu);
      F(x, y - 0.088f * k, 0.108f * k, 0.1f * k, -1, n); F(x, y + 0.092f * k, 0.125f * k, 0.115f * k, -1, n);
      F(x, y - 0.088f * k, 0.046f * k, 0.04f * k, -1, 0xffF4F1F8u); F(x, y + 0.092f * k, 0.056f * k, 0.048f * k, -1, 0xffF0ECF5u);
      shine(-0.3f, -0.4f, 0.1f, 0.055f, 0.85f); if (LV) shine(-0.43f, -0.28f, 0.035f, 0.035f, 0.6f); break; }
    case 1: { /* a pair of dice: one, then the other, gives a little hop */
      float a = hop(t + ph, 4.0f, 0.5f), b = hop(t + ph + 3.6f, 4.0f, 0.5f);
      die(0.24f, -0.23f - 0.05f * a, 0.3f, 0xffE5484Fu, WHITE, 3); die(-0.21f, 0.2f - 0.05f * b, 0.34f, 0xffFAF6F0u, 0xff2C2438u, 5); break; }
    case 2: { /* a basketball, bouncing in place */
      const uint32_t o = 0xffEE8136, s = 0xff4A2424; CY -= 0.05f * R * fabsf(sinf(t * 1.6f + ph)); float th = TH(0.02f);
      INKED { paint(-0.6f, 0.6f, o); P(0, 0, 0.6f, 0.6f, -1); } lift(0, 0, 0.6f, 0.6f, -1, o); light(0, 0, 0.6f, 0.6f, o);
      F(0, 0, th, 0.59f, -1, s); F(0, 0, 0.59f, th, -1, s);
      bow(0.83f, 0, 0.5f, PI - 0.79f, PI + 0.79f, th, s); bow(-0.83f, 0, 0.5f, -0.79f, 0.79f, th, s);
      if (LV) shine(-0.24f, -0.42f, 0.09f, 0.045f, 0.55f); break; }
    case 3: { /* a record, turning: its label's mark goes round */
      const uint32_t l = 0xffF2655C; float a = t * 2.2f + ph;
      INKED { grad(-0.62f, 0.62f, 0xff262330u, 0xff08070Au); GI = 0xff8F89ABu; P(0, 0, 0.63f, 0.63f, -1); }
      hoop(0, 0, 0.55f, TH(0.01f), fade(WHITE, 0.16f)); hoop(0, 0, 0.45f, TH(0.01f), fade(WHITE, 0.16f)); if (LV) { hoop(0, 0, 0.5f, TH(0.006f), fade(WHITE, 0.1f)); hoop(0, 0, 0.39f, TH(0.006f), fade(WHITE, 0.12f)); hoop(0, 0, 0.34f, TH(0.008f), fade(WHITE, 0.12f)); }
      S(-0.3f, -0.32f, 0.2f, 0.2f, 1, fade(0xffC9C2F0u, 0.5f)); S(0.3f, 0.32f, 0.2f, 0.2f, 1, fade(0xffC9C2F0u, 0.35f));
      G(0, 0, 0.25f, 0.25f, -1, lit(l, 0.15f), shd(l, 0.25f)); hoop(0, 0, 0.21f, TH(0.01f), fade(WHITE, 0.4f));
      bow(0, 0, 0.14f, a, a + 0.9f, TH(0.02f), 0xffFFF1DCu);
      F(0, 0, 0.045f, 0.045f, -1, 0xffF4F0F8u); F(0, 0, 0.022f, 0.022f, -1, 0xff2A2634u); break; }
    case 4: { /* headphones, nodding to something */
      const uint32_t c = 0xffF06A5E, b = 0xffF3EEF6; CY += 0.02f * R * sinf(t * 5 + ph);
      bow(0, 0.06f, 0.48f, PI, 2 * PI, 0.06f + INK, ink(b)); bow(0, 0.06f, 0.48f, PI, 2 * PI, 0.06f, 0xffEDE7F3u);
      if (LV) arc(0, 0.06f, 0.49f, 1.2f * PI, 1.45f * PI, 0.022f, WHITE);
      for (int s = -1; s <= 1; s += 2) { INKED { grad(0, 0.5f, 0xff5A5470u, 0xff2A2638u); P(s * 0.36f, 0.25f, 0.085f, 0.21f, 0.07f); } /* the cushion, then the cup over it */
        INKED { paint(-0.05f, 0.56f, c); P(s * 0.5f, 0.25f, 0.13f, 0.25f, 0.12f); } lift(s * 0.5f, 0.25f, 0.13f, 0.25f, 0.12f, c);
        if (LV) F(s * 0.52f, 0.25f, 0.03f, 0.12f, -1, fade(shd(c, 0.8f), 0.45f)); shine(s * 0.5f - 0.05f, 0.1f, 0.03f, 0.05f, 0.6f); } break; }
    case 5: { /* a camera: now and then its flash goes */
      const uint32_t b = 0xffF0E8DA, l = 0xff9A5B45; float fl = hop(t + ph, 5.5f, 0.35f);
      INKED { paint(-0.5f, 0.5f, b); P(-0.36f, -0.31f, 0.09f, 0.07f, 0.03f); P(0.02f, -0.33f, 0.2f, 0.13f, 0.06f); P(0, 0.08f, 0.6f, 0.39f, 0.13f); }
      G(0, 0.16f, 0.6f, 0.2f, 0.02f, l, shd(l, 0.45f)); if (LV) { F(0, -0.045f, 0.6f, TH(0.008f), -1, fade(WHITE, 0.5f)); F(0, 0.365f, 0.6f, TH(0.008f), -1, fade(SHADE, 0.3f)); }
      F(0.43f, -0.16f, 0.09f, 0.06f, 0.025f, 0xff6A6478u); F(0.43f, -0.16f, 0.07f, 0.042f, 0.018f, col_mix(0xffCFE6F2u, WHITE, fl)); F(-0.45f, -0.16f, 0.04f, 0.04f, -1, 0xffE5484Fu);
      INKED { grad(-0.2f, 0.4f, 0xff6E6880u, 0xff2A2636u); P(0, 0.11f, 0.3f, 0.3f, -1); } F(0, 0.11f, 0.235f, 0.235f, -1, 0xff1C1926u);
      G(0, 0.11f, 0.2f, 0.2f, -1, 0xff2F4E8Cu, 0xff5FB2DCu); F(0, 0.11f, 0.095f, 0.095f, -1, 0xff182238u); shine(-0.075f, 0.03f, 0.055f, 0.05f, 0.9f); if (LV) shine(0.075f, 0.19f, 0.025f, 0.025f, 0.6f);
      if (fl > 0) S(0.43f, -0.16f, 0.3f, 0.3f, 1, fade(WHITE, 0.9f * fl)); break; }
    case 6: { /* a light bulb, its light coming and going */
      const uint32_t y = 0xffFFD552, m = 0xffAEB4C6; float k = 0.5f + 0.5f * sinf(t * 1.8f + ph);
      S(0, -0.16f, 0.72f, 0.72f, 1, fade(0xffFFE890u, 0.4f + 0.45f * k));
      INKED { grad(0.3f, 0.66f, m, shd(m, 0.7f)); P(0, 0.4f, 0.17f, 0.15f, 0.05f); P(0, 0.56f, 0.09f, 0.07f, 0.05f); }
      INKED { grad(-0.62f, 0.3f, lit(y, 0.25f * k), 0xffF5A83Cu); P(0, 0.15f, 0.19f, 0.16f, 0.06f); P(0, -0.17f, 0.43f, 0.43f, -1); }
      S(0, -0.14f, 0.34f, 0.34f, 1, fade(0xffFFF8D8u, 0.45f + 0.45f * k));
      { const uint32_t w = 0xffC86A1E; float th = TH(0.018f); F(-0.1f, 0.12f, th, 0.19f, -1, w); F(0.1f, 0.12f, th, 0.19f, -1, w); arc(-0.05f, -0.08f, 0.05f, PI, 2 * PI, th, w); arc(0.05f, -0.08f, 0.05f, PI, 2 * PI, th, w); } /* the filament */
      for (int i = 0; i < 2; i++) F(0, 0.37f + i * 0.09f, 0.185f, TH(0.018f), -1, 0xff6E7288u);
      shine(-0.22f, -0.37f, 0.085f, 0.06f, 0.9f); if (LV) shine(-0.31f, -0.23f, 0.03f, 0.045f, 0.7f); break; }
    case 7: { /* a mug of coffee, steaming */
      const uint32_t c = 0xff4BA3C9, h = shd(c, 0.2f);
      hoop(0.34f, 0.15f, 0.24f + INK, 0.09f + 2 * INK, ink(c)); hoop(0.34f, 0.15f, 0.24f, 0.09f, h);
      INKED { paint(-0.22f, 0.6f, c); P(-0.08f, 0.17f, 0.41f, 0.4f, 0.16f); P(-0.08f, -0.14f, 0.41f, 0.1f, -1); } lift(-0.08f, 0.17f, 0.41f, 0.4f, 0.16f, c);
      F(-0.08f, 0.24f, 0.41f, 0.075f, 0.005f, 0xffFFF3E0u); if (LV) F(-0.08f, 0.24f, 0.41f, TH(0.012f), -1, 0xffF29C52u);
      F(-0.08f, -0.14f, 0.38f, 0.085f, -1, lit(c, 0.55f)); G(-0.08f, -0.13f, 0.33f, 0.06f, -1, 0xff4A2A20u, 0xff8A5638u); if (LV) shine(-0.38f, 0.06f, 0.022f, 0.08f, 0.5f);
      for (int i = 0; i < 3; i++) for (int j = 0, n = LV ? 8 : 4; j < n; j++) { float q = j / (float)(n - 1), v = -0.29f - q * (i == 1 ? 0.33f : 0.24f); /* (three threads of steam, wavering) */
        S(-0.28f + i * 0.2f + 0.035f * sinf(q * 5 - t * 2 + i + ph), v, 0.065f, 0.1f, 1, fade(WHITE, (LV ? 0.55f : 0.7f) * (1 - 0.65f * q))); }
      break; }
    case 8: { /* an alarm clock: its minutes go by, now and then it shakes */
      const uint32_t c = 0xffE8574F, n = 0xff37304A; float z = hop(t + ph, 6.0f, 0.9f), j = z > 0 ? 0.018f * sinf(t * 45) * z : 0; CX += j * R;
      INKED { grad(0.3f, 0.7f, 0xff7A7690u, 0xff3A364Cu); for (int s = -1; s <= 1; s += 2) K(s * 0.3f, 0.44f, s * 0.4f, 0.6f, 0.07f, 0.05f); }
      INKED { grad(-0.7f, -0.25f, 0xffFFD25Cu, 0xffE09A30u); P(0, -0.52f, 0.03f, 0.1f, -1); P(0, -0.62f, 0.07f, 0.045f, -1); for (int s = -1; s <= 1; s += 2) P(s * 0.31f + j, -0.42f, 0.19f, 0.17f, -1); }
      INKED { paint(-0.46f, 0.6f, c); P(0, 0.08f, 0.53f, 0.53f, -1); } lift(0, 0.08f, 0.53f, 0.53f, -1, c);
      F(0, 0.08f, 0.42f, 0.42f, -1, shd(c, 0.6f)); G(0, 0.08f, 0.4f, 0.4f, -1, 0xffF1ECF4u, WHITE);
      for (int k = 0; k < (LV ? 12 : 4); k++) { float a = k * 2 * PI / (LV ? 12 : 4), r = !LV || k % 3 == 0 ? 0.03f : 0.014f; F(cosf(a) * 0.33f, 0.08f + sinf(a) * 0.33f, r, r, -1, n); }
      { float a = t * 0.35f + ph; hand(0, 0.08f, a / 12 - 2.4f, 0.17f, 0.034f, n); hand(0, 0.08f, a, 0.27f, 0.024f, n); } F(0, 0.08f, 0.05f, 0.05f, -1, c);
      shine(-0.39f, -0.5f, 0.05f, 0.035f, 0.75f); shine(0.23f, -0.5f, 0.05f, 0.035f, 0.75f); break; }
    case 9: { /* an arcade stick, pushed from side to side */
      const uint32_t b = 0xff5B6BD6, r = 0xffEE4F5A; float x = 0.17f * sway, y = -0.33f + 0.03f * fabsf(sway);
      INKED { paint(0.16f, 0.62f, b); P(0, 0.4f, 0.54f, 0.2f, 0.1f); } lift(0, 0.43f, 0.54f, 0.17f, 0.1f, b); G(0, 0.28f, 0.51f, 0.085f, -1, lit(b, 0.45f), lit(b, 0.25f));
      F(-0.08f, 0.27f, 0.15f, 0.05f, -1, 0xff2A2840u);
      { float a = atan2f(y - 0.26f, x), l = hypotf(x, y - 0.26f); hand(-0.08f, 0.26f, a, l, 0.05f + INK, 0xff4C4A66u); hand(-0.08f, 0.26f, a, l, 0.05f, 0xffD3D6E4u); }
      INKED { paint(y - 0.26f, y + 0.26f, r); P(x - 0.08f, y, 0.25f, 0.25f, -1); } lift(x - 0.08f, y, 0.25f, 0.25f, -1, r); shine(x - 0.18f, y - 0.12f, 0.065f, 0.045f, 0.85f);
      INKED { paint(0.18f, 0.32f, 0xffFFCF4Au); P(0.3f, 0.255f, 0.1f, 0.055f, -1); } if (LV) shine(0.27f, 0.235f, 0.035f, 0.012f, 0.7f);
      if (LV) for (int s = -1; s <= 1; s += 2) F(s * 0.44f, 0.5f, 0.022f, 0.022f, -1, fade(shd(b, 1), 0.7f)); break; }
    case 10: { /* a rubber duck, bobbing */
      const uint32_t y = 0xffFFD23F, o = 0xffF58A2E; CY += 0.025f * R * sway; CX += 0.02f * R * sinf(t * 0.9f + ph);
      KM = LV ? 0.7f : 1; INKED { grad(-0.55f, 0.58f, y, 0xffEFA02Au); K(0.43f, 0.12f, 0.6f, -0.07f, 0.14f, 0.05f); P(0.06f, 0.28f, 0.52f, 0.29f, -1); P(-0.16f, -0.2f, 0.32f, 0.32f, -1); } KM = 1;
      lift(0.06f, 0.28f, 0.52f, 0.29f, -1, y); lift(-0.16f, -0.2f, 0.32f, 0.32f, -1, y); light(-0.16f, -0.2f, 0.32f, 0.32f, y);
      INKED { paint(-0.24f, -0.02f, o); P(-0.5f, -0.14f, 0.15f, 0.05f, -1); P(-0.47f, -0.08f, 0.1f, 0.045f, -1); } F(-0.5f, -0.1f, 0.12f, TH(0.009f), -1, fade(ink(o), 0.8f));
      F(-0.26f, -0.28f, 0.062f, 0.075f, -1, DARK); F(-0.28f, -0.31f, 0.024f, 0.024f, -1, WHITE);
      if (LV) S(-0.12f, -0.1f, 0.1f, 0.07f, 1, fade(0xffFF8A50u, 0.6f));
      INKED { grad(0.05f, 0.45f, lit(y, 0.15f), 0xffE8952Au); P(0.2f, 0.24f, 0.24f, 0.13f, -1); P(0.32f, 0.17f, 0.13f, 0.09f, -1); } break; }
    case 11: { /* a cactus in its pot, a flower on it */
      const uint32_t g = 0xff56B368, c = 0xffD9774E, d = shd(g, 0.7f); float w = 0.012f * sway;
      INKED { paint(-0.5f, 0.3f, g); P(-0.27f, 0.02f, 0.2f, 0.075f, -1); P(-0.4f + w, -0.1f, 0.085f, 0.19f, -1); P(0.27f, -0.06f, 0.2f, 0.075f, -1); P(0.4f + w, -0.2f, 0.085f, 0.21f, -1); P(w * 0.5f, -0.06f, 0.2f, 0.42f, -1); }
      lift(w * 0.5f, -0.06f, 0.2f, 0.42f, -1, g); for (int s = -1; s <= 1; s++) F(s * 0.095f + w * 0.5f, 0, TH(0.01f), s ? 0.25f : 0.3f, -1, fade(d, 0.55f));
      if (LV) { for (int k = 0; k < 9; k++) F(-0.14f + (k % 3) * 0.14f + w * 0.5f, -0.3f + (k / 3) * 0.19f + (k % 3 == 1 ? 0.08f : 0), 0.013f, 0.013f, -1, 0xffFFF6D8u); for (int s = -1; s <= 1; s += 2) { F(s * 0.4f + w, -0.16f, 0.012f, 0.012f, -1, 0xffFFF6D8u); F(s * 0.4f + w, -0.05f, 0.012f, 0.012f, -1, 0xffFFF6D8u); } }
      for (int k = 0; k < 5; k++) { float a = k * 2 * PI / 5 - PI / 2; F(w + cosf(a) * 0.07f, -0.5f + sinf(a) * 0.07f, 0.06f, 0.06f, -1, 0xffF5619Au); } F(w, -0.5f, 0.045f, 0.045f, -1, 0xffFFE07Au);
      INKED { paint(0.24f, 0.68f, c); P(0, 0.46f, 0.28f, 0.19f, 0.09f); } ao(0, 0.39f, 0.3f, 0.07f, 0.6f);
      INKED { paint(0.22f, 0.4f, lit(c, 0.1f)); P(0, 0.3f, 0.35f, 0.085f, 0.04f); } if (LV) F(-0.06f, 0.255f, 0.22f, 0.016f, -1, fade(WHITE, 0.4f)); break; }
    case 12: { /* a doughnut, turning slowly */
      const uint32_t d = 0xffD99A55, p = 0xffF77FAE; static const uint32_t C[4] = { 0xffFFFFFF, 0xffFFE066, 0xff6FD3F2, 0xff8A5CE0 }; float a0 = t * 0.25f + ph;
      hoop(0, 0, 0.62f + INK, 0.45f + 2 * INK, ink(d)); hoop(0, 0, 0.62f, 0.45f, d); hoop(0, 0, 0.6f, 0.06f, fade(shd(d, 0.6f), 0.5f));
      for (int k = 0; k < 9; k++) { float a = a0 + k * 2 * PI / 9, r = 0.1f + 0.022f * (k % 3); F(cosf(a) * 0.445f, sinf(a) * 0.445f, r, r, -1, p); } /* (the icing's uneven edge) */
      hoop(0, 0, 0.51f, 0.29f, p); hoop(0, 0, 0.42f, 0.1f, fade(WHITE, 0.18f)); hoop(0, 0, 0.25f, 0.03f, fade(shd(p, 0.7f), 0.5f));
      for (int k = 0, n = LV ? 15 : 9; k < n; k++) { float a = a0 + k * 2 * PI / n, r = k % 3 == 0 ? 0.3f : k % 3 == 1 ? 0.45f : 0.38f, b = k * 2.1f + a0, l = 0.021f; /* (sprinkles, each its own way) */
        for (int q = -1; q <= 1; q++) F(cosf(a) * r + cosf(b) * l * q, sinf(a) * r + sinf(b) * l * q, 0.021f, 0.021f, -1, C[k % 4]); }
      if (LV) { shine(-0.27f, -0.35f, 0.07f, 0.032f, 0.55f); } break; }
    case 13: { /* popcorn: a kernel jumps */
      const uint32_t r = 0xffE2474F, w = 0xffFFF8EE, c = 0xffFFEBB0; float j = hop(t + ph, 3.0f, 0.7f);
      static const float B[11][3] = { { -0.3f, -0.16f, 0.12f }, { 0.3f, -0.16f, 0.12f }, { -0.2f, -0.32f, 0.13f }, { 0.21f, -0.31f, 0.13f }, { 0.01f, -0.41f, 0.14f }, { -0.1f, -0.22f, 0.12f }, { 0.11f, -0.21f, 0.12f }, { -0.33f, -0.28f, 0.08f }, { 0.34f, -0.28f, 0.08f }, { -0.12f, -0.47f, 0.09f }, { 0.13f, -0.47f, 0.09f } };
      INKED { paint(-0.75f, -0.5f, c); P(0.05f, -0.46f - 0.18f * j, 0.07f, 0.06f, -1); P(0.1f, -0.49f - 0.18f * j, 0.05f, 0.05f, -1); }
      INKED { grad(-0.56f, 0, c, 0xffF2B84Cu); for (int k = 0; k < 11; k++) P(B[k][0], B[k][1], B[k][2], B[k][2], -1); }
      for (int k = 0; k < (LV ? 11 : 5); k++) { S(B[k][0] + 0.02f, B[k][1] + 0.05f, B[k][2] * 0.8f, B[k][2] * 0.6f, 1, fade(0xffE39A2Eu, 0.6f)); F(B[k][0] - 0.03f, B[k][1] - 0.03f, B[k][2] * 0.5f, B[k][2] * 0.45f, -1, fade(0xffFFFDF0u, 0.9f)); }
      INKED { grad(-0.1f, 0.64f, w, 0xffDDD0DCu); P(0, 0.25f, 0.4f, 0.36f, 0.06f); }
      for (int k = -1; k <= 1; k++) G(k * 0.27f, 0.25f, 0.07f, 0.36f, 0.01f, r, shd(r, 0.4f));
      F(0, -0.085f, 0.42f, 0.035f, -1, 0xffFFFDF8u); F(0, -0.05f, 0.4f, TH(0.008f), -1, fade(SHADE, 0.25f)); S(0.32f, 0.28f, 0.12f, 0.34f, 1, fade(SHADE, 0.16f)); break; }
    case 14: { /* a rocket, its flame flickering, stars by it */
      const uint32_t w = 0xffF6F2FA, r = 0xffEC5158; float f = 0.5f + 0.5f * sinf(t * 17 + ph) * sinf(t * 11); CY += 0.02f * R * sway;
      if (LV) { static const float Z[5][3] = { { -0.6f, -0.3f, 0.022f }, { 0.55f, -0.42f, 0.026f }, { 0.64f, 0.08f, 0.018f }, { -0.46f, -0.56f, 0.018f }, { -0.68f, 0.14f, 0.016f } }; for (int k = 0; k < 5; k++) F(Z[k][0], Z[k][1], Z[k][2], Z[k][2], -1, fade(WHITE, 0.55f + 0.45f * sinf(t * 2 + k * 2))); }
      INKED { paint(0.4f, 0.75f, 0xffFF9A3Cu); K(0, 0.46f, 0, 0.6f + 0.06f * f, 0.11f, 0.035f); } K(0, 0.44f, 0, 0.53f + 0.05f * f, 0.065f, 0.02f); F(0, 0.47f, 0.055f, 0.07f, -1, 0xffFFE98Au);
      KM = LV ? 0.7f : 1.2f; INKED { paint(0.0f, 0.56f, r); for (int s = -1; s <= 1; s += 2) K(s * 0.19f, 0.18f, s * 0.38f, 0.42f, 0.13f, 0.055f); }
      INKED { grad(0.35f, 0.5f, 0xff7A7690u, 0xff3A364Cu); P(0, 0.41f, 0.13f, 0.055f, 0.03f); } KM = LV ? 0.7f : 1;
      INKED { grad(-0.5f, 0.4f, w, 0xffC9BEDAu); P(0, 0.02f, 0.235f, 0.36f, 0.2f); K(0, -0.24f, 0, -0.6f, 0.215f, 0.05f); } lift(0, 0.02f, 0.235f, 0.36f, 0.2f, w);
      paint(-0.7f, -0.36f, r); K(0, -0.44f, 0, -0.6f, 0.128f, 0.05f); KM = 1; F(0, 0.25f, 0.226f, 0.035f, 0.01f, r);
      F(0, -0.1f, 0.135f, 0.135f, -1, 0xff6A6684u); G(0, -0.1f, 0.1f, 0.1f, -1, 0xff3F7FC4u, 0xff8FDAF5u); shine(-0.035f, -0.14f, 0.032f, 0.028f, 0.9f); break; }
    default: { /* a traffic light, going through its colours */
      const uint32_t y = 0xffF7BE3C; static const uint32_t C[3] = { 0xffFF4A48, 0xffFFC02E, 0xff3EDC7A }; float q = fmodf(t + ph, 7.0f); int on = q < 3 ? 2 : q < 4 ? 1 : 0;
      INKED { grad(-0.6f, 0.6f, 0xff5A566Cu, 0xff2A2636u); for (int k = -1; k <= 1; k++) P(0, k * 0.39f - 0.03f, 0.4f, 0.06f, 0.04f); } /* (its hoods, at both sides) */
      INKED { paint(-0.66f, 0.66f, y); P(0, 0, 0.3f, 0.64f, 0.13f); } lift(0, 0, 0.3f, 0.64f, 0.13f, y); G(0, 0, 0.225f, 0.575f, 0.1f, 0xff3A364Au, 0xff24212Eu);
      for (int k = 0; k < 3; k++) { float v = (k - 1) * 0.37f; uint32_t c = k == on ? C[k] : col_mix(C[k], 0xff24212Eu, 0.68f);
        if (k == on) S(0, v, 0.3f, 0.3f, 1, fade(C[k], 0.75f));
        G(0, v, 0.155f, 0.155f, -1, k == on ? lit(c, 0.35f) : c, c); if (k == on) S(-0.02f, v - 0.03f, 0.1f, 0.1f, 1, fade(WHITE, 0.6f)); shine(-0.055f, v - 0.075f, 0.045f, 0.028f, k == on ? 0.9f : 0.3f); } break; }
  }
}
void objface_draw(int obj, float cx, float cy, float r, float edge, int lv, float t, float ph) { CX = cx; CY = cy; R = r; INK = edge; LV = lv; KM = 1; PASS = 2; object(obj, t, ph); }
