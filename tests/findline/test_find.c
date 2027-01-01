/* tests/findline: "Find a line": what answers, without a screen */
#include "core/findline.h"
#include <stdio.h>
#include <string.h>
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)

static void t_find(void) {
  char b[300]; find_fold("\xc3\x88 gi\xc3\xa0 <i>TARDI!</i>", b, sizeof b); CHECK(!strcmp(b, " e gia tardi "), "folded: \"%s\"", b); find_fold("{\\an8}\xc5\xbd\xc5\x9b\xc5\x82 Stra\xc3\x9f" "e\\Nna\xc3\xafve, \xc5\x93uvre", b, sizeof b); CHECK(!strcmp(b, " zsl strase naive ouvre "), "folded: \"%s\"", b); find_fold("\xd0\x9f\xd1\x80\xd0\x98\xd0\xb2\xd1\x91\xd1\x82", b, sizeof b); CHECK(!strcmp(b, " \xd0\xbf\xd1\x80\xd0\xb8\xd0\xb2\xd0\xb5\xd1\x82 "), "Russian: \"%s\"", b);
  for (size_t c = 1; c < 12; c++) { find_fold("\xe8\xa1\x8c\xe3\x81\x93 a", b, c); CHECK(strlen(b) < c, "cap %zu", c); } find_fold("\xff\xc3", b, sizeof b); CHECK(!strcmp(b, " "), "broken bytes");
  Cue c[] = { { 200, 202, "You\xe2\x80\x99re gonna need a bigger boat" }, { 10, 12, "<i>\xc3\x88 gi\xc3\xa0</i> tardi," }, { 12.5, 14, "dobbiamo andare!" }, { 60, 62, "L'uomo \xc3\xa8 qui" }, { 60, 62, "L'uomo \xc3\xa8 qui" }, { 100, 103, "We're gonna need\\Na bigger boat." }, { 300, 301, "\xe3\x81\x9d\xe3\x81\x86\xe3\x81\xa0\xe3\x80\x81\xe8\xa1\x8c\xe3\x81\x93\xe3\x81\x86" }, { 400, 401, "{\\an8}" } };
  FindText f = { 0 }; FindHit h[FIND_HITS]; find_take(&f, c, 8); CHECK(f.n == 6, "%d lines: one twice, one empty", f.n);
  CHECK(find_query(&f, "gia tar", h, FIND_HITS) == 1 && h[0].t == 10 && !h[0].two, "while typing"); CHECK(find_query(&f, "TARDI dobbiamo", h, FIND_HITS) == 1 && h[0].t == 10 && h[0].two, "over two lines"); find_show(&f, h, b, sizeof b); CHECK(!strcmp(b, "\xc3\x88 gi\xc3\xa0 tardi, dobbiamo andare!"), "shown: %s", b);
  CHECK(find_query(&f, "bigger boat", h, FIND_HITS) == 2 && h[0].t == 100 && h[1].t == 200, "as they are said"); CHECK(find_query(&f, "boat bigger", h, FIND_HITS) == 2 && h[0].score == 1, "the words in any order"); CHECK(find_query(&f, "bigger boat", h, 1) == 1, "so many"); CHECK(find_query(&f, "luomo", h, FIND_HITS) == 1 && h[0].t == 60, "an apostrophe left out"); CHECK(find_query(&f, "youre gonna", h, FIND_HITS) == 1 && h[0].t == 200, "the same, in English");
  CHECK(!find_query(&f, "", h, FIND_HITS) && !find_query(&f, "  ", h, FIND_HITS) && !find_query(&f, "e", h, FIND_HITS) && !find_query(&f, "nessuno", h, FIND_HITS), "nothing for nothing"); CHECK(find_query(&f, "\xe8\xa1\x8c", h, FIND_HITS) == 1 && find_query(&f, "\xe3\x81\xa0", h, FIND_HITS) == 1, "Japanese: in the middle of it");
  for (size_t k = 1; k < 30; k++) { find_show(&f, h, b, k); CHECK(strlen(b) < k, "cut at %zu", k); } find_take(&f, NULL, 0); CHECK(!f.n && !find_query(&f, "gia", h, 9), "none"); char big[3000]; memset(big, 'a', 2999); big[2999] = 0; Cue l = { 1, 2, big }; find_take(&f, &l, 1); CHECK(find_query(&f, big, h, 9) >= 0, "a huge line"); find_drop(&f); }
int main(void) { t_find(); printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
