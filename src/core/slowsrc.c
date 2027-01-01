#include "core/slowsrc.h"
#include <string.h>
#define MAXS 32
static struct { struct { double at, d; } s[MAXS]; int n, phase, skip, offers, never; double since, jump, quiet; } S; /* phase: 0 watching, 1 the line asked, 2 to look for one, 3 looking or offered */
void slow_film(void) { memset(&S, 0, sizeof S); S.jump = -1e9; }
void slow_source(double now) { S.n = 0; S.since = 0; S.phase = 0; S.jump = now; S.quiet = now + 30; }
void slow_seek(double now) { S.jump = now; if (S.since) S.skip = 1; }
int slow_count(void) { return S.n; }
int slow_tick(int loading, double now) {
  if (loading && !S.since) { S.since = now; S.skip = now - S.jump < 15; }
  else if (!loading && S.since) { double d = now - S.since; if (d >= 1 && !S.skip) { if (S.n == MAXS) memmove(S.s, S.s + 1, sizeof S.s[0] * (size_t)--S.n); S.s[S.n].at = now; S.s[S.n++].d = d; } S.since = 0; }
  while (S.n && now - S.s[0].at > SLOW_WINDOW) memmove(S.s, S.s + 1, sizeof S.s[0] * (size_t)--S.n);
  if (S.phase == 2) { S.phase = 3; S.offers++; return SLOW_FIND; }
  if (S.phase || S.never || now < S.quiet) return SLOW_NONE;
  double on = S.since && !S.skip ? now - S.since : 0, sum = on; for (int i = 0; i < S.n; i++) sum += S.s[i].d;
  if ((S.n >= 3 && sum >= 6) || on >= 20 || (S.n && sum >= 30)) { S.phase = 1; return SLOW_LINE; }
  return SLOW_NONE; }
void slow_line(int ok, double now) { if (S.phase != 1) return; if (ok) { S.phase = 2; return; } S.phase = 0; S.quiet = now + 60; }
void slow_quiet(double secs, double now) { S.phase = 0; S.n = 0; S.quiet = now + secs; if (secs <= 0 || S.offers >= SLOW_MAX) S.never = 1; }
int slow_fits(double cur, double cand, double secs, double mbps) {
  if (cur <= 0 || cand <= 0) return 1; double need = secs > 0 ? cur * 8 / secs / 1e6 : 0; return cand <= cur * (mbps > 0 && need > mbps * 0.6 ? 0.65 : 1.05); }
