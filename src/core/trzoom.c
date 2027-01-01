#include "core/trzoom.h"
#include <math.h>
#define W 1920.0f
#define H 1080.0f
TzGeom tz_page(int vw, int vh) {
  TzGeom g; float f = (float)vw / vh, h = W / f; g.r = 0; g.cx = 0; g.cy = 0; g.cw = W; g.ch = H;
  if (f >= 1.77f && h >= 809) { /* 16:9 to nearly scope: its box on the screen is the size it has full screen, all the way */
    float z = 1.025f + 0.125f * fminf(1, (h - 809) / (H - 809)); g.ch = fminf(h, H); g.vw = W * z; g.vh = h * z; g.vx = (W - g.vw) / 2;
    g.vy = fminf(0, fmaxf(g.ch - g.vh, 399.5f - g.vh / 2)); return g; }
  if (f >= 1.77f) g.ch = 809; /* (scope: a hair taller than full screen, no strip left bare above the foot) */
  const float bx = -24, by = -10, bw = 1968, bh = 819; float k = bw / vw > bh / vh ? bw / vw : bh / vh;
  g.vw = vw * k; g.vh = vh * k; g.vx = bx + (bw - g.vw) / 2; g.vy = by + (bh - g.vh) / 2; return g; }
TzGeom tz_card(int vw, int vh, float x, float y, float w, float h) {
  float va = (float)vw / vh, ca = w / h, bars = va > 1.70f && va < 1.82f ? 1.34f : 1.0f, sw = (va > ca ? vh * ca : vw) / bars, k = w / sw; TzGeom g;
  g.vw = vw * k; g.vh = vh * k; g.vx = x + (w - g.vw) / 2; g.vy = y + (h - g.vh) / 2; g.cx = x; g.cy = y; g.cw = w; g.ch = h; g.r = 26; return g; }
TzGeom tz_screen(int vw, int vh, float s) {
  TzGeom g; g.vw = roundf(vw * s); g.vh = roundf(vh * s); g.vx = roundf((W - g.vw) / 2); g.vy = roundf((H - g.vh) / 2); g.r = 0;
  g.cx = fmaxf(0, g.vx); g.cy = fmaxf(0, g.vy); g.cw = fminf(W, g.vx + g.vw) - g.cx; g.ch = fminf(H, g.vy + g.vh) - g.cy; return g; }
TzGeom tz_mix(const TzGeom *a, const TzGeom *b, float k) {
  if (k <= 0) return *a; if (k >= 1) return *b;
#define M(f) g.f = a->f + (b->f - a->f) * k
  TzGeom g; M(vx); M(vy); M(vw); M(vh); M(cx); M(cy); M(cw); M(ch); M(r); return g;
#undef M
}
int tz_cut(const TzGeom *g, int vw, int vh, float s[4], float d[4]) {
  if (vw <= 0 || vh <= 0 || g->vw <= 0 || g->vh <= 0) return 0;
  float x0 = fmaxf(fmaxf(g->vx, g->cx), 0), y0 = fmaxf(fmaxf(g->vy, g->cy), 0), x1 = fminf(fminf(g->vx + g->vw, g->cx + g->cw), W), y1 = fminf(fminf(g->vy + g->vh, g->cy + g->ch), H);
  if (x1 - x0 < 2 || y1 - y0 < 2) return 0;
  float kx = g->vw / vw, ky = g->vh / vh;
  s[0] = (x0 - g->vx) / kx; s[1] = (y0 - g->vy) / ky; s[2] = (x1 - x0) / kx; s[3] = (y1 - y0) / ky;
  if (s[0] < 0) s[0] = 0; if (s[1] < 0) s[1] = 0; if (s[0] + s[2] > vw) s[2] = vw - s[0]; if (s[1] + s[3] > vh) s[3] = vh - s[1];
  d[0] = x0; d[1] = y0; d[2] = x1 - x0; d[3] = y1 - y0; return 1; }
float tz_ease(double t) { if (t <= 0) return 0; if (t >= 1) return 1; return (float)(t * t * t * (t * (t * 6 - 15) + 10)); }
double tz_ease_at(float v) { if (v <= 0) return 0; if (v >= 1) return 1; double lo = 0, hi = 1; for (int i = 0; i < 40; i++) { double m = (lo + hi) / 2; if (tz_ease(m) < v) lo = m; else hi = m; } return (lo + hi) / 2; }
