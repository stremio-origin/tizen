/* tests/still: "Are you still watching?" (src/screens/still.c): when it asks, what the remote does, and its card in
   every language that has its words, right to left too. Given a folder, it writes the card there */
#include "svg.h"
#include "words.h"
#include "screens/still.c"
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { if (++fails < 30) { printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } } while (0)
static int lg; const char *T(const char *k) { for (int i = 0; i < NKEYS; i++) if (!strcmp(KEYS[i], k)) return WORDS[lg][i]; CHECK(0, "no words for %s", k); return k; }
static const char *lim = NULL; const char *store_get(const char *k, const char *d) { CHECK(!strcmp(k, "stillAsk"), "%s", k); return lim ? lim : d; }
void gfx_shadow(float x, float y, float w, float h, float r, float b, uint32_t c) { (void)x; (void)y; (void)w; (void)h; (void)r; (void)b; (void)c; }
void gfx_rrect_v(float x, float y, float w, float h, float r, uint32_t a, uint32_t b) { (void)b; gfx_rrect(x, y, w, h, r, a); }
static int run(int limit, int n, double touchEvery) { /* n episodes of 40 minutes, a key every touchEvery s (0: only at the start); the episode after which it asks, 0 none */
  static char v[8]; static double base = 0; base += 1e6; snprintf(v, sizeof v, "%d", limit); lim = v;
  for (int e = 1; e <= n; e++) { double now = base + e * 2400, last = touchEvery > 0 ? base + floor(e * 2400 / touchEvery) * touchEvery : base; if (still_ask(now, last)) return e; } return 0; }
int main(int argc, char **argv) {
  const char *dir = argc > 1 ? argv[1] : NULL; char p[400];
  CHECK(run(3, 12, 0) == 3, "after three alone"); CHECK(run(2, 12, 0) == 2, "after two"); CHECK(run(6, 12, 0) == 6, "after six"); CHECK(!run(0, 12, 0), "never"); CHECK(!run(3, 12, 1200), "someone there");
  CHECK(run(3, 12, 4900) == 0 && run(4, 12, 7300) == 0, "a key now and then: from there again"); CHECK(run(3, 12, 9700) == 3, "then nobody"); lim = "x"; CHECK(still_limit() == 0, "%d", still_limit()); lim = "99"; CHECK(still_limit() == 3, "out of range"); lim = NULL; CHECK(still_limit() == 3, "by default");
  { double b = 5e8; CHECK(!still_ask(b, b - 9000) && !still_ask(b + 2400, b - 9000) && still_ask(b + 4800, b - 9000), "three"); still_open("X", "", b); still_close(); CHECK(!still_ask(b + 7200, b + 4810), "an answer: from one again"); }
  /* the remote */
  static const struct { int k, sel, want; } R[] = { { K_OK, 0, STILL_GO }, { K_OK, 1, STILL_STOP }, { K_BACK, 0, STILL_STOP }, { K_STOP, 0, STILL_STOP }, { K_EXIT, 0, STILL_STOP }, { K_PLAY, 1, STILL_GO }, { K_PLAYPAUSE, 0, STILL_GO }, { K_UP, 0, STILL_NONE }, { K_FF, 0, STILL_NONE }, { K_PAUSE, 0, STILL_NONE } };
  CHECK(still_key(K_OK) == STILL_NONE, "not asking");
  for (size_t i = 0; i < sizeof R / sizeof *R; i++) { still_open("The Office", "S2 E5", 100); if (R[i].sel) still_key(K_RIGHT); CHECK(still_key(R[i].k) == R[i].want, "key %d on %d", R[i].k, R[i].sel); still_close(); CHECK(!still_on(), "closed"); }
  still_open("A", "B", 100); nudged = 0; still_key(K_LEFT); CHECK(nudged == 1, "the edge"); still_key(K_RIGHT); still_key(K_RIGHT); CHECK(nudged == 2, "the other"); CHECK(still_tick(0.016f, 100 + STILL_WAIT - 1) == STILL_NONE && still_tick(0.016f, 101 + STILL_WAIT) == STILL_STOP, "nobody answers"); still_close(); CHECK(still_tick(0.016f, 9999) == STILL_NONE, "closed: nothing more");
  /* its card */
  static const char *const NAME[] = { "The Office", "Il Signore degli Anelli: Gli Anelli del Potere, la serie con il nome pi\xc3\xb9 lungo che ci sia al mondo", "" };
  for (lg = 0; lg < NLG; lg++) for (int r = 0; r < 2; r++) for (int s = 0; s < 2; s++) for (int n = 0; n < 3; n++) {
    rtlOn = r; still_open(NAME[n], n == 2 ? "" : "S2 E5", 100); if (s) still_key(K_RIGHT); for (int i = 0; i < 60; i++) still_tick(1 / 60.0f, 101);
    snprintf(p, sizeof p, "%s/still-%s%s.svg", dir ? dir : "", LG[lg], r ? "-rtl" : ""); svg_open(dir && !s && !n && (!lg || !r) ? p : NULL); still_draw(); svg_close(); CHECK(!noff && !ncl, "what it pushed");
    int nt = 0; float cx = 0, cw = 0; for (int i = 0; i < nbox; i++) if (box[i].what == 'a') { cx = box[i].x; cw = box[i].w; } CHECK(cw > 0, "the highlight");
    for (int i = 0; i < nbox; i++) if (box[i].what == 't') { nt++; CHECK(box[i].x >= SB_W / 2 - Q.w[0] - Q.w[1] - 900 && box[i].x >= 80 && box[i].x + box[i].w <= SB_W - 80, "words out"); } CHECK(nt >= 4 - (n == 2), "%d lines", nt);
    CHECK(fabsf(Q.x[s] - cx) < 1 && fabsf(Q.w[s] - cw) < 1, "%s: the highlight on its answer", LG[lg]); CHECK((Q.x[0] < Q.x[1]) == !r, "their order"); CHECK(still_ptr(Q.x[1] + 5, Q.y + 5, 1) == STILL_STOP && still_ptr(Q.x[0] + 5, Q.y + 5, 1) == STILL_GO && still_ptr(Q.x[0] + 5, Q.y - 5, 1) == STILL_NONE, "pointed at");
    still_close(); for (int i = 0; i < 60; i++) still_tick(1 / 60.0f, 101); nbox = 0; still_draw(); CHECK(!nbox, "gone"); }
  printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
