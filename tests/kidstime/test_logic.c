/* tests/kidstime: a Kids profile's minutes of the day (src/core/kidstime.c), with the real store */
#include "core/kidstime.h"
#include "core/store.h"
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
static void t_kids(void) {
  time_t d1 = at(2027, 1, 31, 18), d2 = at(2027, 2, 1, 8); CHECK(kidstime_left("a", d1) == -1 && !kidstime_limit("a"), "no limit"); kidstime_add("a", d1, 50); CHECK(!store_root_node("kidsTime") || !kidstime_limit("a"), "nothing kept for it"); int m = 0, n = 0; do { m = kidstime_step(m); n++; } while (m && n < 20); CHECK(n == 7, "%d choices", n);
  kidstime_set("a", 60); CHECK(kidstime_left("a", d1) == 3600, "an hour"); kidstime_add("a", d1, 1000); kidstime_add("a", d1, 600); CHECK(kidstime_left("a", d1) == 2000 && kidstime_left("b", d1) == -1, "what is left"); kidstime_add("a", d1, 9000); CHECK(!kidstime_left("a", d1), "over"); kidstime_more("a", d1, 30); CHECK(kidstime_left("a", d1) == 1800, "half an hour from now, whatever was over: %.0f", kidstime_left("a", d1));
  CHECK(kidstime_left("a", d2) == 3600, "the day after"); kidstime_add("a", d2, 60); CHECK(kidstime_left("a", d2) == 3540, "its own count"); kidstime_set("a", 30); CHECK(kidstime_left("a", d2) == 1740, "changed during the day"); kidstime_set("a", 0); CHECK(kidstime_left("a", d2) == -1, "taken away"); }

int main(void) { static char d[] = "/tmp/sb_kidstime_XXXXXX"; store_init(mkdtemp(d)); t_kids(); printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
