/* tests/linestep: "Line by line": which lines it stops at, and where a press goes, without a screen */
#include "core/linestep.h"
#include <stdio.h>
#include <string.h>
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
static void t_lines(void) {
  static const Cue c[] = { { 10, 12, "<i>Chi \xc3\xa8 l\xc3\xa0?</i>" }, { 5, 7, "[una porta sbatte]" }, { 20, 22, "- Sono io.\n- Entra." }, { 20.1, 22, "Piano!" }, { 30, 31, "\xe2\x99\xaa la la \xe2\x99\xaa" }, { 40, 41, "{\\an8}Ferma{\\i1}ti\\Nl\xc3\xac" }, { 41.1, 43, "Fermati l\xc3\xac" }, { 50, 51, "..." }, { 60, 61, "(ride) Ma dai" }, { 70, 71, "\xe2\x80\xa6" }, { 80, 82, "\xe3\x81\x82\xe3\x81\xae" } };
  StepText x; memset(&x, 0, sizeof x); CHECK(step_at(&x, 5) == -1 && step_go(&x, 5, -1, 1) == -1, "nothing yet"); step_take(&x, c, sizeof c / sizeof *c); CHECK(x.n == 6, "%d lines", x.n); for (int i = 0; i < x.n && fails; i++) printf("  %.1f %s\n", x.l[i].s, x.l[i].t);
  CHECK(!strcmp(x.l[0].t, "Chi \xc3\xa8 l\xc3\xa0?") && !strcmp(x.l[1].t, "- Sono io. - Entra. Piano!") && !strcmp(x.l[2].t, "la la") && !strcmp(x.l[3].t, "Fermati l\xc3\xac") && !strcmp(x.l[4].t, "Ma dai"), "the words alone: %s | %s | %s | %s", x.l[0].t, x.l[1].t, x.l[2].t, x.l[3].t); CHECK(x.l[3].e == 43, "drawn twice: one, to its end");
  CHECK(step_at(&x, 3) == -1 && step_at(&x, 10 - STEP_LEAD) == 0 && step_at(&x, 15) == 0 && step_at(&x, 999) == 5, "the one begun");
  CHECK(step_go(&x, 3, -1, -1) == -1 && step_go(&x, 3, -1, 1) == 0, "before the first"); CHECK(step_go(&x, 21.8, -1, -1) == 1, "its beginning"); CHECK(step_go(&x, 20.5, -1, -1) == 0, "just begun: the one before"); CHECK(step_go(&x, 11, -1, -1) == 0, "the first: itself");
  CHECK(step_go(&x, 20 - STEP_LEAD, -1, 1) == 2, "landed on one, the next"); CHECK(step_go(&x, 90, 2, -1) == 1 && step_go(&x, 1, 2, 1) == 3, "pressed again at once: from the one chosen"); CHECK(step_go(&x, 90, 0, -1) == -1 && step_go(&x, 90, 5, 1) == -1 && step_go(&x, 90, -1, 1) == -1, "the ends");
  step_take(&x, NULL, 0); CHECK(!x.n, "let go"); Cue big[3]; static char l[3000]; memset(l, 'a', sizeof l - 1); for (int i = 0; i < 3; i++) big[i] = (Cue){ i * 0.1, 9, l }; step_take(&x, big, 3); CHECK(x.n == 1 && strlen(x.l[0].t) < 900, "very long ones"); step_drop(&x); }

int main(void) { t_lines(); printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
