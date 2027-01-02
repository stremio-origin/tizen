/* the faces' test: every one of the 16 characters and the 16 objects draws, stays inside its disc (no pixel past the edge),
   costs a few dozen shapes (no stutter on a grid of them), and the seed names the same one everywhere */
#include "ui/face.h"
#include "ui/gfx.h"
#include <stdio.h>
#include <math.h>
static int n; static float out; static float CX0, CY0, R0;
void gfx_circle(float cx, float cy, float r, uint32_t c) { n++; float d = hypotf(cx - CX0, cy - CY0) + r - R0; if (d > out) out = d; }
void gfx_rrect(float x, float y, float w, float h, float r, uint32_t c) { n++; /* a stadium: its two end circles and its middle */
  float rr = fminf(r, fminf(w, h) / 2); float cs[4][2] = { { x + rr, y + rr }, { x + w - rr, y + rr }, { x + rr, y + h - rr }, { x + w - rr, y + h - rr } };
  for (int i = 0; i < 4; i++) { float d = hypotf(cs[i][0] - CX0, cs[i][1] - CY0) + rr - R0; if (d > out) out = d; } }
void gfx_rrect_v(float x, float y, float w, float h, float r, uint32_t a, uint32_t b) { gfx_rrect(x, y, w, h, r, a); }
void gfx_ring(float x, float y, float w, float h, float r, float t, uint32_t c) { gfx_rrect(x, y, w, h, r, c); }
void gfx_shadow(float x, float y, float w, float h, float r, float b, uint32_t c) { n++; }
int gfx_live_shapes(int on) { static int v; int w = v; v = on; return w; }
void gfx_opacity_push(float k) {}
void gfx_opacity_pop(void) {}
int main(void) {
  int fails = 0; R0 = 100; CX0 = 300; CY0 = 300;
  for (int k = 0; k < FACE_KINDS; k++) for (int f = 0; f < 40; f++) { face_tick(0.1f); n = 0; out = -1e9f; FaceLife l = { (f % 3) - 1.0f, (f % 2) ? 0.5f : -0.5f, (f % 5) / 4.0f, 0, 0 };
      face_draw(face_starters[k], k % FACE_PALETTES, CX0, CY0, 2 * R0, f % 2 ? &l : NULL, 1);
      if (n < 6 || n > 220) { printf("FAIL character %d: %d shapes\n", k, n); fails++; break; }
      if (out > R0 * 0.02f) { printf("FAIL character %d: %.1f%% past its disc\n", k, out / R0 * 100); fails++; break; } }
  /* the objects: at every size they show at (the editor's row, the grid, a tile, the editor's face), over two minutes of their own moves */
  for (int k = 0; k < FACE_OBJECTS; k++) for (int z = 0; z < 4; z++) { static const float D[4] = { 56, 112, 220, 380 }; static const int MOST[4] = { 90, 110, 160, 200 }; R0 = D[z] / 2; int bad = 0, least = 9999, most = 0;
      for (int f = 0; f < 1200 && !bad; f++) { face_tick(0.1f); n = 0; out = -1e9f; face_draw(FACE_OBJ0 + (unsigned)k, (k + z) % FACE_PALETTES, CX0, CY0, D[z], NULL, 1); if (n < least) least = n; if (n > most) most = n;
        if (n < 8 || n > MOST[z]) { printf("FAIL object %d at %.0f: %d shapes\n", k, D[z], n); bad = 1; } else if (!(out <= R0 * 0.02f)) { printf("FAIL object %d at %.0f: %.1f%% past its disc\n", k, D[z], out / R0 * 100); bad = 1; } }
      fails += bad; if (z == 1 || z == 3) printf("object %2d at %.0f: %d to %d shapes\n", k, D[z], least, most); }
  R0 = 100;
  for (unsigned s = 0; s < 1000; s++) if (face_kind(s) != (int)(s % FACE_KINDS)) { printf("FAIL seed %u\n", s); fails++; break; }
  for (int i = 0; i < FACE_OBJECTS; i++) if (face_kind(FACE_OBJ0 + (unsigned)i) != FACE_KINDS + i) { printf("FAIL object's seed %d\n", i); fails++; } /* (a range of their own) */
  for (unsigned s = FACE_OBJ0 + FACE_OBJECTS; s < 120000; s++) if (face_kind(s) != (int)(s % FACE_KINDS)) { printf("FAIL seed %u\n", s); fails++; break; } /* (past it, characters again: a profile made by the app itself has seeds such as 7919) */
  if (face_kind(4294967295u) != 15 || FACE_OBJECTS != FACE_KINDS) { printf("FAIL the last seed, or one grid larger than the other\n"); fails++; }
  { uint32_t g, f2; for (int p = 0; p < FACE_PALETTES; p++) { face_colors(p, &g, &f2); if (g != f2 || face_glow(0, p) != g || (g >> 24) != 0xff) { printf("FAIL palette %d\n", p); fails++; } } }
  printf(fails ? "%d failed\n" : "faces: all ok\n", fails); return fails != 0;
}
