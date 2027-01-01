/* tests/trailerzoom: the framings between Home and full screen, and the background trailer's decisions around Back */
#include <time.h>
#include <math.h>
static double T0 = 100; static int fake_clock(clockid_t c, struct timespec *t) { (void)c; t->tv_sec = (time_t)T0; t->tv_nsec = (long)((T0 - (double)t->tv_sec) * 1e9); return 0; }
#define clock_gettime fake_clock
#include "../../src/core/bgtrailer.c"
#undef clock_gettime
#include "core/trzoom.h"
static int n, bad;
#define OK(c) do { n++; if (!(c)) { bad++; printf("FAILED %d: %s\n", __LINE__, #c); } } while (0)
/* what bgtrailer.c asks of the app */
static Trailer tr; static int loads, hides, unloads;
const char *store_get(const char *k, const char *d) { (void)k; return d; }
int plat_mem_free_mb(void) { return 500; }
void trailer_cancel(unsigned t) { (void)t; }
const char *trailer_imdb_id(const cJSON *m, const char *id, char *o, size_t cap) { (void)m; snprintf(o, cap, "%s", id); return o; }
const char *trailer_yt_ids(const cJSON *m, char *o, size_t cap) { (void)m; o[0] = 0; (void)cap; return o; }
unsigned trailer_find_meta(const cJSON *m, const char *id, int bg, TrailerCb cb, void *ud) { (void)m; (void)id; (void)bg; cb(&tr, NULL, ud); return 1; }
void sb_meta(const char *type, const char *id, void (*cb)(cJSON *, void *), void *ud) { (void)type; (void)id; cJSON *o = cJSON_CreateObject(); cb(o, ud); cJSON_Delete(o); }
static void h_load(const char *u, const char *m, const char *t, void *ud) { (void)u; (void)m; (void)t; (void)ud; loads++; }
static void h_hide(int now, void *ud) { (void)now; (void)ud; hides++; }
static void h_unload(void *ud) { (void)ud; unloads++; }
static Item it; static double lastKey; static BgtView v;
static void run(double s) { for (double e = T0 + s; T0 < e; T0 += 0.05) { v.idle = (float)(T0 - lastKey); bgt_tick(&v); } }
static void key(void) { lastKey = T0; bgt_key(); }
static void showing(void) { key(); run(12); loads = hides = unloads = 0; key(); run(7); OK(bgt_state() == BGT_LOAD && loads == 1); bgt_playing(); OK(bgt_state() == BGT_SHOW); hides = unloads = 0; }

static int near_(float a, float b, float e) { return fabsf(a - b) <= e; }
static void framings(int vw, int vh, TzGeom a) {
  TzGeom b = tz_screen(vw, vh, fminf(1920.0f / vw, 1080.0f / vh)); float s[4], d[4], ps[4], pd[4], pw = 0, area = 0, worst = 0;
  OK(tz_cut(&b, vw, vh, s, d) && s[0] < 1 && s[1] < 1 && s[2] > vw - 1.5f && s[3] > vh - 1.5f); /* full screen: the whole frame, nothing cut */
  for (int i = 0; i <= 60; i++) { float k = tz_ease(i / 60.0); TzGeom g = tz_mix(&a, &b, k); int ok = tz_cut(&g, vw, vh, s, d);
    int in = ok && d[0] >= 0 && d[1] >= 0 && d[0] + d[2] <= 1920.01f && d[1] + d[3] <= 1080.01f && s[0] >= 0 && s[1] >= 0 && s[2] > 0 && s[3] > 0 && s[0] + s[2] <= vw + 0.01f && s[1] + s[3] <= vh + 0.01f;
    int shape = ok && near_((d[2] / s[2]) / (d[3] / s[3]), 1, 0.02f); /* never stretched */
    int smooth = i == 0 || (fabsf(d[2] * d[3] - area) < 1920 * 1080 * 0.12f && fabsf(g.vw - pw) < 1920 * 0.2f); /* never a jump */
    n++; if (!in || !shape || !smooth) { bad++; printf("FAILED step %d of %dx%d: in %d shape %d smooth %d: %.1f,%.1f %.1fx%.1f -> %.1f,%.1f %.1fx%.1f\n", i, vw, vh, in, shape, smooth, s[0], s[1], s[2], s[3], d[0], d[1], d[2], d[3]); }
    /* the TV takes the box and the part of the frame one after the other: what shows between the two is not stretched either */
    if (i) { float e = fmaxf(fabsf(log2f((d[2] / ps[2]) / (d[3] / ps[3]))), fabsf(log2f((pd[2] / s[2]) / (pd[3] / s[3])))); worst = fmaxf(worst, e); }
    memcpy(ps, s, sizeof s); memcpy(pd, d, sizeof d); pw = g.vw; area = d[2] * d[3]; }
  printf("%dx%d from %.0fx%.0f: between two orders %.2f %% at most\n", vw, vh, a.cw, a.ch, (exp2f(worst) - 1) * 100); if ((float)vw / vh >= 1.77f && a.r == 0) OK(worst < log2f(1.01f)); }

int main(void) {
  static const int S[][2] = { { 1920, 1080 }, { 1280, 720 }, { 1920, 800 }, { 1920, 804 }, { 1920, 1038 }, { 1920, 816 }, { 1920, 784 }, { 854, 480 }, { 1440, 1080 }, { 3840, 2160 }, { 720, 1280 } };
  for (unsigned i = 0; i < sizeof S / sizeof *S; i++) { int vw = S[i][0], vh = S[i][1];
    TzGeom p = tz_page(vw, vh); framings(vw, vh, p);
    /* the page's framing as btrailer.c has always placed it */
    float bw = 1968, bh = 819, k = bw / vw > bh / vh ? bw / vw : bh / vh, Vx = -24 + (bw - vw * k) / 2, Vy = -10 + (bh - vh * k) / 2, s[4], d[4];
    int wide = (float)vw / vh > 1.77f; if (wide && 1920.0f * vh / vw >= 809) OK(tz_cut(&p, vw, vh, s, d) && d[0] == 0 && d[1] == 0 && d[2] == 1920 && d[3] >= 809 && near_(d[3], fminf(1080, 1920.0f * vh / vw), 0.1f) && s[2] > vw * 0.86f); /* (the size it has full screen) */
    else OK(tz_cut(&p, vw, vh, s, d) && d[0] == 0 && near_(d[1], Vy > 0 ? Vy : 0, 0.01f) && near_(d[1] + d[3], fminf(Vy + vh * k, wide ? 809 : 1080), 0.1f) && near_(s[0], -Vx / k, 1) && near_(s[1], (d[1] - Vy) / k, 1));
    TzGeom c = tz_card(vw, vh, 96, 560, 640, 360); framings(vw, vh, c); OK(tz_cut(&c, vw, vh, s, d) && near_(d[0], 96, 0.1f) && near_(d[1], 560, 0.1f) && near_(d[2], 640, 0.1f) && near_(d[3], 360, 0.1f)); }
  OK(tz_ease(0) == 0 && tz_ease(1) == 1 && tz_ease(-1) == 0 && tz_ease(2) == 1); for (int i = 1; i < 20; i++) { OK(tz_ease(i / 20.0) > tz_ease((i - 1) / 20.0)); OK(near_((float)tz_ease_at(tz_ease(i / 20.0)), i / 20.0f, 0.001f)); }

  BgtHooks h = { h_load, h_hide, h_unload, NULL }; bgt_init(&h); snprintf(it.id, sizeof it.id, "tt1375666"); snprintf(it.type, sizeof it.type, "movie"); snprintf(tr.url, sizeof tr.url, "http://x/a.m3u8");
  v.browsing = 1; v.focused = &it; lastKey = T0;
  /* full screen, then Back: it plays on, though that Back was a key a moment ago */
  showing(); OK(bgt_handoff() != NULL && bgt_state() == BGT_OFF); v.blocked = 1; run(20); v.blocked = 0; key(); bgt_handed_end(1);
  v.focused = NULL; run(1.5); v.focused = &it; run(60); OK(bgt_state() == BGT_SHOW && hides == 0 && loads == 1 && unloads == 0);
  { Trailer other = tr; snprintf(other.lang, sizeof other.lang, "en"); bgt_handoff(); bgt_handed_now(&other); key(); bgt_handed_end(1); run(5); const Trailer *t = bgt_handoff(); OK(t && !strcmp(t->lang, "en")); bgt_handed_end(1); hides = 0; run(5); OK(bgt_state() == BGT_SHOW && loads == 1); } /* its language changed there: full screen again, that one */
  key(); OK(bgt_state() == BGT_GONE && hides == 1); run(2); OK(unloads == 1); run(6); OK(loads == 2); /* any other key: stopped as always, and another starts at rest */
  /* back, and it ends soon after: not started again before a key */
  showing(); bgt_handoff(); key(); bgt_handed_end(1); run(1); bgt_ended(); run(30); OK(loads == 1 && bgt_state() == BGT_OFF); key(); run(7); OK(loads == 2);
  /* Back stops it where it is, Back goes on with it */
  showing(); lastKey = T0; OK(bgt_halt() && bgt_state() == BGT_HALT && !bgt_halt()); run(90); OK(bgt_state() == BGT_HALT && loads == 1 && unloads == 0);
  OK(bgt_go_on() && bgt_state() == BGT_SHOW && !bgt_go_on()); run(60); OK(bgt_state() == BGT_SHOW && loads == 1);
  bgt_halt(); key(); OK(bgt_state() == BGT_GONE); run(2); OK(unloads == 1 && bgt_state() == BGT_OFF); /* stopped, then a move: let go */
  showing(); bgt_halt(); v.blocked = 1; run(1.5); OK(bgt_state() != BGT_HALT); v.blocked = 0; /* a menu over it: let go */
  showing(); bgt_halt(); bgt_release_now(); OK(bgt_state() == BGT_OFF && unloads == 1); /* a film played: the decoder is free */
  OK(!bgt_halt() && !bgt_go_on());
  printf("trailerzoom: %d checks, %d failed\n", n, bad); return bad != 0; }
