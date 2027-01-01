/* tests/slowsrc: when another source is offered (src/core/slowsrc.c): the stops counted, the line tried first, jumps left
   out, the offers at most, and which sizes ask less of the line */
#include "core/slowsrc.h"
#include <stdio.h>
#include <string.h>
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
/* so many seconds of film, a stop of d every so often: the first thing asked for, and when */
static double T0 = 1000; static int play(double secs, double every, double d, double *when) { double next = T0 + every; for (double t = T0; t < T0 + secs; t += 0.1) { int load = t >= next && t < next + d; if (t >= next + d) next = t + every; int r = slow_tick(load, t); if (r) { *when = t - T0; T0 = t; return r; } } T0 += secs; return 0; }
static void t_slow(void) {
  double w = 0; slow_film(); CHECK(!play(3600, 600, 6, &w), "a stop now and then: nothing"); slow_film(); CHECK(!play(3600, 30, 0.6, &w), "blinks: nothing");
  slow_film(); CHECK(play(600, 40, 4, &w) == SLOW_LINE && w < 200, "three stops in a few minutes: the line first (%.0f s)", w); CHECK(!slow_tick(0, T0 + 1), "nothing more until it answers"); slow_line(0, T0 + 2); T0 += 2; CHECK(!play(55, 10, 4, &w), "the line slow: quiet for a minute"); CHECK(play(120, 10, 4, &w) == SLOW_LINE, "then it is tried again");
  slow_line(1, T0); CHECK(slow_tick(0, T0) == SLOW_FIND, "the line fine: another source"); CHECK(!play(300, 10, 4, &w), "once"); slow_quiet(600, T0); CHECK(!play(590, 10, 4, &w), "no answer: ten minutes"); CHECK(play(300, 10, 4, &w) == SLOW_LINE, "and then again");
  slow_line(1, T0); slow_tick(0, T0); slow_quiet(0, T0); CHECK(!play(7200, 10, 4, &w), "no thanks: never again for this film");
  slow_film(); T0 += 100; CHECK(play(100, 5, 60, &w) == SLOW_LINE && w > 20 && w < 30, "one long stop (%.0f s)", w);
  slow_film(); T0 += 100; int any = 0; for (int i = 0; i < 20; i++) { slow_seek(T0); for (double t = 0; t < 30; t += 0.1) any |= slow_tick(t < 6, T0 + t); T0 += 30; } CHECK(!any && !slow_count(), "the loading after a jump is not the source's");
  slow_film(); T0 += 100; play(130, 40, 4, &w); slow_source(T0); CHECK(!slow_count(), "another source: from zero"); for (int i = 0; i < SLOW_MAX; i++) { CHECK(play(900, 10, 4, &w) == SLOW_LINE, "offer %d", i); slow_line(1, T0); CHECK(slow_tick(0, T0) == SLOW_FIND, "offer %d", i); if (i < SLOW_MAX - 1) slow_source(T0); } slow_quiet(1, T0); CHECK(!play(3600, 10, 4, &w), "three offers for a film at most");
  double G = 1e9; CHECK(slow_fits(10 * G, 10.2 * G, 7200, 0) && !slow_fits(10 * G, 20 * G, 7200, 0), "never a heavier one"); CHECK(slow_fits(10 * G, 9 * G, 7200, 100), "a fast line: as heavy will do"); CHECK(!slow_fits(20 * G, 19 * G, 7200, 25) && slow_fits(20 * G, 8 * G, 7200, 25), "a line just enough for it: a lighter one"); CHECK(slow_fits(0, 5 * G, 7200, 10) && slow_fits(5 * G, 0, 7200, 10), "sizes not known"); }
int main(void) { t_slow(); printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
