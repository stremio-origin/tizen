/* tests/subsrise: run.sh takes the code under test out of the app's sources (part.h) */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define SB_W 1920
#define SB_H 1080
#define WHITE_A(a) ((uint32_t)(a))
static int checks, fails;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
/* ---- the player's side ---- */
static struct { struct { float v, to; } subB; } P; static int posPct = 8; static int pos_pct(void) { return posPct; }
typedef struct { int x, y, w, h; } PicRect; typedef struct { int cw, ch, n; PicRect r[4]; } PicFrame;
static int picNt; static unsigned picTex[4]; static float drawnY[4], drawnH[4]; static int nDrawn;
static void gfx_image(unsigned t, float x, float y, float w, float h, float r, uint32_t c, float a, float b, float d, float e) { (void)t; (void)x; (void)w; (void)r; (void)c; (void)a; (void)b; (void)d; (void)e; drawnY[nDrawn] = y; drawnH[nDrawn++] = h; }
/* ---- the pointer's side ---- */
enum { K_OK = 1 };
#define PTR_DEDUPE 0.35
typedef struct { void (*focus)(int, int); void (*act)(int, int); int a, b, shield; } Hit;
static struct { float x, y; double okKeyAt, clickAt; int eatUp, down; Hit act; } PTR; static double nowV = 10;
#define NOW nowV
static Hit under; static int okDown, okUp, acted, focused, crumbClick;
static int saver_on(void) { return 0; } static int player_open(void) { return 0; } static void ptr_show(void) {} static void ptr_hush(void) {} static void idle_touch(void) {} static void ptr_keep(const Hit *h) { (void)h; }
static const Hit *hit_at(float x, float y) { (void)x; (void)y; return &under; } static int hit_same(const Hit *a, const Hit *b) { return a->focus == b->focus && a->a == b->a; }
static void key_core(int k, int down, int rep) { (void)rep; if (k == K_OK) { if (down) okDown++; else okUp++; } }
static void on_focus(int a, int b) { (void)a; (void)b; focused++; } static void own_act(int a, int b) { (void)a; (void)b; acted++; }
void player_ptr(int type, float x, float y) { (void)type; (void)x; (void)y; }
#include "part.h"

static void line(int pct, float lift, float vy, double want) { posPct = pct; P.subB.to = lift > 0 ? lift : SB_H * pct / 100.0f; double g = line_of(vy, SB_H - 2 * vy); CHECK(fabs(g - want) < .1, "styled: position %d, controls to %d: raised by %.2f %%, not %.2f", pct, (int)lift, g, want); }
static void pics(float lift, PicRect a, PicRect b, float ya, float yb) { /* two pictures on a 1920x1080 page, the controls up to lift */
  PicFrame f = { 1920, 1080, 2, { a, b } }; posPct = 8; P.subB.v = lift; picNt = 2; nDrawn = 0; pics_loop(&f, 1, 1, 0, 0);
  CHECK(nDrawn == 2 && fabsf(drawnY[0] - ya) < .6f && fabsf(drawnY[1] - yb) < .6f, "pictures: controls to %d: at %.0f and %.0f, not %.0f and %.0f", (int)lift, drawnY[0], drawnY[1], ya, yb); }
static void held(const char *what, void (*act)(int, int)) { /* pressed, kept down, let go */
  under = (Hit){ on_focus, act, 3, 0, 0 }; memset(&PTR, 0, sizeof PTR); okDown = okUp = acted = focused = 0; nowV += 5;
  app_pointer_button(1, 500, 500); CHECK(okDown == 1 && focused == 1, "%s: a press is not an OK going down, so nothing can be held", what); CHECK(!okUp, "%s: let go too early", what);
  nowV += 1; app_pointer_button(0, 500, 500); CHECK(okUp == 1 && !acted, "%s: the release is not an OK coming up", what); }

int main(void) {
  /* the lines the file styles: 8 % is the script's own place; the controls are 420 high, the seek bar 200, a tray 62 % */
  line(8, 0, 0, 0); line(20, 0, 0, 12); line(0, 0, 0, 0); line(8, 420, 0, 38.89); line(8, 200, 0, 18.52); line(45, 486, 0, 37); line(8, 669.6f, 0, 62);
  line(8, 420, 140, 35); line(8, 100, 140, 0); /* black bars of 140 above and below the picture */
  /* picture subtitles: the lowest edge goes above the controls, all of the bottom together, the top left alone */
  PicRect sign = { 600, 80, 700, 60 }, l1 = { 600, 900, 700, 50 }, l2 = { 600, 960, 700, 50 };
  pics(86.4f, sign, l2, 80, 960); pics(420, sign, l2, 80, 610); pics(420, l1, l2, 550, 610); pics(200, l1, l2, 770, 830);
  PicRect high = { 600, 560, 700, 50 }; pics(200, sign, high, 80, 560); /* above the seek bar already */
  held("a face", FACE_ACT); held("a source", SOURCE_ACT);
  printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
