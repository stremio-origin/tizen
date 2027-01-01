/* tests/calendar: how long until an episode is out (src/core/countdown.c) and the Calendar tab (src/screens/cal.c), by the
   remote's keys, in Rome's time. Given a folder, it writes the page there */
#include <time.h>
static time_t fakeNow; static time_t test_time(time_t *t) { if (t) *t = fakeNow; return fakeNow; }
#include "svg.h"
#define time test_time
#include "screens/cal.c"
#undef time
const char *i18n_lang(void) { return "it"; }
#include "words.h"
const char *T(const char *k) { for (size_t i = 0; i < sizeof IT / sizeof *IT; i++) if (!strcmp(IT[i][0], k)) return IT[i][1]; return k; }
const char *T2(const char *en, const char *k1, const char *v1, const char *k2, const char *v2) { static char b[8][256]; static int r; char *o = b[r = (r + 1) & 7]; size_t n = 0;
  for (const char *p = T(en); *p && n < 250;) { const char *k[2] = { k1, k2 }, *v[2] = { v1, v2 }; int hit = 0; for (int i = 0; i < 2 && !hit; i++) if (k[i] && *p == '{' && !strncmp(p + 1, k[i], strlen(k[i])) && p[1 + strlen(k[i])] == '}') { n += (size_t)snprintf(o + n, 256 - n, "%s", v[i]); p += strlen(k[i]) + 2; hit = 1; } if (!hit) o[n++] = *p++; } o[n] = 0; return o; }
const char *T1(const char *en, const char *k, const char *v) { return T2(en, k, v, NULL, NULL); }
void sb_fmt_runtime(int mn, char *o, size_t cap) { if (mn >= 60) snprintf(o, cap, mn % 60 ? "%d h %d min" : "%d h", mn / 60, mn % 60); else snprintf(o, cap, "%d min", mn); }
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { if (++fails < 30) { printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } } while (0)
TopNav topNav; static int toBar; void topnav_focus(void) { toBar++; }
static char opened[64]; void app_go(Scr s, const void *p, int back) { (void)back; if (s == SCR_DETAIL) snprintf(opened, sizeof opened, "%s", ((const DetailParams *)p)->it.videoId); }
GLuint img_get(const char *u, int w, int h, float *a) { (void)u; (void)w; (void)h; if (a) *a = 0.66f; return 0; } void gfx_shadow(float x, float y, float w, float h, float r, float b, uint32_t c) { (void)x; (void)y; (void)w; (void)h; (void)r; (void)b; (void)c; }
/* what comes out, as the addons say it */
static CalEnt E[40]; static int nE;
void cal_start(void) {} void cal_tick(void) {} int cal_busy(void) { return 0; } unsigned cal_version(void) { return 1; } int cal_entries(const CalEnt **o) { *o = E; return nE; }
const CalEnt *cal_next(double now) { const CalEnt *b = NULL; for (int i = 0; i < nE; i++) if (E[i].kind == CAL_EP && air_coming(E[i].at, E[i].air, now) && (!b || E[i].at < b->at)) b = &E[i]; return b; }
static void ent(const char *iso, const char *name, int s, int e, const char *sub, int kind) { CalEnt *c = &E[nE++]; memset(c, 0, sizeof *c); snprintf(c->name, sizeof c->name, "%s", name); snprintf(c->sub, sizeof c->sub, "%s", sub); snprintf(c->id, sizeof c->id, "tt%d", nE); snprintf(c->videoId, sizeof c->videoId, "tt%d:%d:%d", nE, s, e);
  snprintf(c->type, sizeof c->type, kind == CAL_EP ? "series" : "movie"); c->kind = kind; c->s = s; c->e = e; c->air = air_time(iso, &c->at); c->ymd = air_ymd(c->at, c->air); }
static void say(const char *iso, const char *nowIso, int secs, const char *want) { double at, now; int k = air_time(iso, &at); air_time(nowIso, &now); char o[96]; air_in(at, k, now, secs, o, sizeof o); CHECK(!strcmp(o, want), "%s from %s: \"%s\", not \"%s\"", iso, nowIso, o, want); }
static void show(const char *dir, const char *name) { char p[400]; snprintf(p, sizeof p, "%s/%s.svg", dir ? dir : "", name); svg_open(dir ? p : NULL); nhit = 0; draw(); svg_close(); for (int i = 0; i < nbox; i++) if (box[i].what == 't') CHECK(box[i].x >= 40 && box[i].x + box[i].w <= 1880 && box[i].y >= 90 && box[i].y + box[i].h <= 1081, "%s: words at %.0f %.0f %.0f", name, box[i].x, box[i].y, box[i].w); }
int main(int argc, char **argv) {
  const char *dir = argc > 1 ? argv[1] : NULL; setenv("TZ", "Europe/Rome", 1); tzset(); double a, b;
  CHECK(air_time("", &a) == AIR_NONE && air_time(NULL, &a) == AIR_NONE && air_time("TBA", &a) == AIR_NONE && air_time("2026-13-01", &a) == AIR_NONE, "not dates");
  CHECK(air_time("2026-12-04", &a) == AIR_DAY && air_time("2026-12-04T00:00:00.000Z", &b) == AIR_DAY && a == b && air_ymd(a, AIR_DAY) == 20261204, "a day"); CHECK(air_time("2026-12-04T00:00:00+09:00", &a) == AIR_DAY && air_ymd(a, AIR_DAY) == 20261204, "a day, whatever its zone: %d", air_ymd(a, AIR_DAY));
  CHECK(air_time("2026-12-04T23:30:00.000Z", &a) == AIR_AT && air_ymd(a, AIR_AT) == 20261205, "half past midnight here: the day after"); CHECK(air_time("2026-12-04T02:00:00+02:00", &a) == AIR_AT && air_time("2026-12-04T00:00:01Z", &b) && a == b - 1, "a zone of its own");
  say("2026-12-04T20:00:00.000Z", "2026-12-02T14:50:00Z", 0, "Tra 2 g 5 h"); say("2026-12-04T20:00:00.000Z", "2026-12-04T16:39:30Z", 0, "Tra 3 h 20 min"); say("2026-12-04T20:00:00.000Z", "2026-12-04T19:47:25Z", 1, "Tra 12 min 35 s");
  say("2026-12-04T20:00:00.000Z", "2026-12-04T19:59:55Z", 1, "Tra 0 min 05 s"); say("2026-12-04T20:00:00.000Z", "2026-12-04T19:59:55Z", 0, "Tra 1 min"); say("2026-12-04T20:00:00.000Z", "2026-12-04T20:00:00Z", 1, ""); say("2026-12-24T20:00:00.000Z", "2026-12-04T10:00:00Z", 1, "Tra 20 giorni");
  say("2026-12-04T00:00:00.000Z", "2026-12-01T10:00:00Z", 1, "Tra 3 giorni"); say("2026-12-04", "2026-12-03T22:59:00Z", 1, "Domani"); say("2026-12-04", "2026-12-03T23:01:00Z", 1, "Oggi"); say("2026-12-04", "2026-12-04T22:59:00Z", 1, "Oggi"); say("2026-12-04", "2026-12-04T23:01:00Z", 1, "");
  say("2026-03-30", "2026-03-28T12:00:00Z", 0, "Tra 2 giorni"); /* (the clocks change in between) */
  { double at, now; int k = air_time("2026-12-30T20:00:00Z", &at); air_time("2026-12-01T00:00:01Z", &now); double last = 1e18; for (; now < at; now += 977) { CHECK(air_coming(at, k, now), "coming"); double left = at - now; CHECK(left < last, "down"); last = left; char o[96]; air_in(at, k, now, 1, o, sizeof o); CHECK(o[0], "always something said"); } }
  /* the page: 31 December, 13:10 in Rome */
  air_time("2026-12-31T12:10:00Z", &a); fakeNow = (time_t)a;
  ent("2026-12-20T00:00:00.000Z", "Severance", 3, 1, "S3 E1", CAL_EP); ent("2026-12-31T21:00:00.000Z", "Stranger Things", 5, 8, "S5 E8 \xc2\xb7 Il finale di stagione con un titolo davvero molto lungo", CAL_EP); ent("2026-12-31T00:00:00.000Z", "Un film salvato", 0, 0, "Film", CAL_FILM);
  ent("2027-01-02T20:00:00.000Z", "One Piece", 22, 1, "S22 E1", CAL_EP); for (int i = 0; i < 6; i++) ent("2027-01-08T19:00:00.000Z", "Una serie dal nome piuttosto lungo per la lista", 2, 1 + i, "S2 \xc2\xb7 Episodio", CAL_EP);
  enter(NULL); CHECK(C.sd == 31 && C.sm == 12 && C.cnt[31] == 2 && C.cnt[20] == 1, "today picked, its two"); CHECK(cal_next(a) == &E[1], "the soonest"); C.fade.on = 0; show(dir, "cal-1-dicembre");
  key(K_OK); CHECK(C.mode == 1, "into the list"); show(dir, "cal-2-lista"); key(K_OK); CHECK(!strcmp(opened, "tt2:5:8"), "opens %s", opened); key(K_BACK); CHECK(C.mode == 0, "out of it");
  key(K_CH_UP); C.fade.on = 0; CHECK(C.sm == 1 && C.sy == 2027 && C.sd == 31 && C.cnt[2] == 1 && C.cnt[8] == 6, "January"); for (int i = 0; i < 23; i++) key(K_LEFT); CHECK(C.sd == 8, "the 8th"); C.fade.on = 0; key(K_OK); for (int i = 0; i < 9; i++) key(K_DOWN); CHECK(C.li == 5 && C.top == 1, "its last"); show(dir, "cal-3-gennaio");
  key(K_BACK); for (int i = 0; i < 2; i++) key(K_UP); CHECK(toBar == 1 && C.sd == 1, "Up from the first week: the bar (%d %d)", toBar, C.sd);
  unsigned r = 3; static const int KS[] = { K_LEFT, K_RIGHT, K_UP, K_DOWN, K_OK, K_BACK, K_CH_UP, K_CH_DOWN }; for (int i = 0; i < 4000; i++) { r = r * 1103515245u + 12345; key(KS[(r >> 16) & 7]); CHECK(C.sm >= 1 && C.sm <= 12 && C.sd >= 1 && C.sd <= dim(C.sy, C.sm) && C.vy == C.sy && C.vm == C.sm, "a day that is"); if (i % 40 == 0) { C.fade.on = 0; show(NULL, "any"); } }
  printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
