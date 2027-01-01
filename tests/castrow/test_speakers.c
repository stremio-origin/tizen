/* tests/castrow: who is talking, as the subtitles for the hard of hearing name them, without a screen */
#include "core/speakers.h"
#include <stdio.h>
#include <string.h>
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
static const char *who(const char *l) { static char b[40]; b[0] = 0; return speaker_of(l, b, sizeof b) ? b : ""; }
static void t_speak(void) {
  static const char *const P[][2] = { { "MARIO: Where were you?", "MARIO" }, { "- DR. ROSSI: No.", "DR. ROSSI" }, { "[Mario] Here I am.", "Mario" }, { "<i>ANNA:</i> Hello", "" }, { "<i>ANNA: Hello</i>", "ANNA" }, { "MARIO (whispering): Quiet", "MARIO" }, { "{\\an8}MAN 2: Hey", "MAN 2" }, { "He said: no", "" }, { "[door slams]", "" }, { "(MUSIC)", "" },
    { "At 10:30 we go", "" }, { "Plain words", "" }, { "", "" }, { ":", "" }, { "A: x", "" }, { "NOTE:nothing", "" }, { "JOSÉ: ¡Hola!", "JOSÉ" }, { "\xe2\x80\x94 LUCY: Hi", "LUCY" }, { "(Lucy) Hi", "Lucy" } };
  for (size_t i = 0; i < sizeof P / sizeof *P; i++) CHECK(!strcmp(who(P[i][0]), P[i][1]), "\"%s\" gives \"%s\"", P[i][0], who(P[i][0]));
  CHECK(speaker_is("MARIO", "Mario Rossi") && speaker_is("DR. ROSSI", "Doctor Mario Rossi") && speaker_is("Mario Rossi", "Mario Rossi"), "a part's name"); CHECK(!speaker_is("MARIO", "Maria Rossi") && !speaker_is("MAN", "Man in Bar") && !speaker_is("MARIO BIANCHI", "Mario Rossi") && !speaker_is("", "X") && !speaker_is("X", ""), "someone else"); CHECK(speaker_is("Guard", "Guard"), "the very same words");
  Speakers s; memset(&s, 0, sizeof s); speakers_add(&s, "MARIO: Hi\nANNA: Hi yourself", 50); speakers_add(&s, "MARIO: Bye", 70); speakers_add(&s, "MARIO: before", 20); CHECK(s.n == 2 && speakers_last(&s, "Mario Rossi") == 70 && speakers_last(&s, "Anna") == 50 && speakers_last(&s, "Luca") == -1, "when each was last heard");
  for (int i = 0; i < 60; i++) { char b[40]; snprintf(b, sizeof b, "WHO%c%c: x", 'A' + i / 26, 'A' + i % 26); speakers_add(&s, b, 100 + i); } CHECK(s.n == SPK_MAX && speakers_last(&s, "WHOCH") == 159 && speakers_last(&s, "Mario Rossi") == -1, "a crowd: the latest kept"); }

int main(void) { t_speak(); printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
