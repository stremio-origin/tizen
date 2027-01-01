/* tests/said: "What did they say?": which subtitles it puts on, and when its stretch is over */
#include "core/said.h"
#include <stdio.h>
#include <strings.h>
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
static int same(const char *a, const char *b) { return !strncasecmp(a, b, 2); }

static void t_said(void) {
  const char *w[3] = { "ita", "eng", "jpn" };
  SaidSub l[] = { { 0, "eng", 0, 0, 0, 0, 0 }, { 1, "ita", 1, 0, 0, 0, 0 }, { 2, "ita", 0, 0, 1, 0, 0 }, { 100000, "ita", 0, 0, 0, 1, 0 }, { 4, "ita", 0, 0, 0, 0, 1 }, { 5, "ita", 0, 0, 0, 0, 0 } };
  CHECK(said_pick(l, 6, w, 3, same) == 5, "the plain one of the file"); CHECK(said_pick(l, 5, w, 3, same) == 4, "for the hard of hearing before a download"); CHECK(said_pick(l, 4, w, 3, same) == 100000, "words before pictures"); CHECK(said_pick(l, 3, w, 3, same) == 2, "pictures before a forced one");
  CHECK(said_pick(l, 2, w, 3, same) == 0, "only a forced one in Italian: the next language"); CHECK(said_pick(l + 1, 1, w, 3, same) == -1, "never a forced one alone"); CHECK(said_pick(l, 0, w, 3, same) == -1, "none"); SaidSub c = { 9, "ita", 0, 1, 0, 0, 0 }; CHECK(said_pick(&c, 1, w, 3, same) == -1, "nor the commentary's");
  const char *e[2] = { "", NULL }; CHECK(said_pick(l, 6, e, 2, same) == -1, "no language known");
  CHECK(!said_on() && !said_over(5) && !said_again(9, 1), "off"); said_begin(100, 90); CHECK(said_on() && !said_over(90) && !said_over(100.3), "until the place it was asked at"); CHECK(said_over(100.7) && !said_on() && !said_over(200), "then over, once");
  said_begin(100, 90); CHECK(said_again(95, 85) && !said_over(99) && said_over(101), "asked again: further back, the same end"); said_begin(100, 90); CHECK(said_over(20), "gone far back"); said_begin(100, 90); CHECK(!said_over(80), "a little back: still"); said_drop(); CHECK(!said_on() && !said_over(300), "dropped"); }

int main(void) { t_said(); printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
