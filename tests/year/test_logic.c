/* tests/year: what is kept of a profile's year (src/core/yearlog.c), with the real store */
#include "core/store.h"
#include "core/yearlog.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
Uint32 SDL_GetTicks(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (Uint32)(t.tv_sec * 1000 + t.tv_nsec / 1000000); }
void plat_thread_background(int n) { (void)n; }
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)

static time_t at(int y, int mo, int d, int h) { struct tm m; memset(&m, 0, sizeof m); m.tm_year = y - 1900; m.tm_mon = mo - 1; m.tm_mday = d; m.tm_hour = h; m.tm_isdst = -1; return mktime(&m); }
static void t_year(void) {
  cJSON *m = cJSON_Parse("{\"genres\":[\"Drama\",\"Comedy\"],\"cast\":[\"Anna\",\"Mario\"]}"), *k = cJSON_Parse("{\"links\":[{\"category\":\"Genres\",\"name\":\"Drama\"},{\"category\":\"Cast\",\"name\":\"Anna\"},{\"category\":\"imdb\",\"name\":\"9\"}]}"); YearSum s; CHECK(!yearlog_sum(2027, &s), "nothing yet");
  yearlog_watch("tt1", "Uno", m, at(2027, 1, 5, 20), 600); yearlog_watch("tt2", "Due", k, at(2027, 3, 5, 20), 900); yearlog_watch("tt1", "Uno", m, at(2027, 3, 6, 20), 600); yearlog_watch("", "x", m, at(2027, 3, 6, 20), 600); yearlog_watch("tt3", "x", NULL, at(1970, 1, 2, 0), 600); yearlog_watch("tt1", "x", m, at(2027, 3, 6, 20), -5); yearlog_done(1, at(2027, 3, 6, 20)); yearlog_done(0, at(2027, 3, 6, 20)); yearlog_done(0, at(2027, 3, 6, 20)); yearlog_series("tt5", at(2027, 3, 6, 20)); yearlog_series("tt5", at(2027, 4, 6, 20));
  CHECK(yearlog_sum(2027, &s) && s.secs == 2100 && s.month[0] == 600 && s.month[2] == 1500 && s.films == 1 && s.eps == 2 && s.series == 1 && s.titles == 2, "the year: %.0f s, %d films, %d episodes, %d series, %d titles", s.secs, s.films, s.eps, s.series, s.titles); CHECK(s.from == at(2027, 1, 5, 20), "from when");
  CHECK(s.ng == 2 && !strcmp(s.g[0].name, "Drama") && s.g[0].s == 2100 && s.na == 2 && !strcmp(s.a[0].name, "Anna") && s.nt == 2 && !strcmp(s.t[0].name, "Uno") && s.t[0].s == 1200, "most of all: %s, %s, %s", s.g[0].name, s.a[0].name, s.t[0].name);
  for (int i = 0; i < 420; i++) { char b[20]; snprintf(b, sizeof b, "ttx%d", i); yearlog_watch(b, b, NULL, at(2027, 5, 1, 20), 60 + i); } yearlog_sum(2027, &s); CHECK(s.titles == 400 && s.nt == 3 && !strcmp(s.t[0].name, "Uno"), "the least watched go: %d", s.titles); yearlog_done(1, at(2028, 1, 1, 1)); yearlog_done(1, at(2029, 1, 1, 1)); yearlog_done(1, at(2030, 1, 1, 1)); CHECK(!yearlog_sum(2027, &s) && yearlog_sum(2028, &s) && yearlog_sum(2030, &s), "three years"); cJSON_Delete(m); cJSON_Delete(k); store_remove("yearLog"); }

int main(void) { static char d[] = "/tmp/sb_year_XXXXXX"; store_init(mkdtemp(d)); t_year(); printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
