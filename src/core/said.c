#include "core/said.h"
#include <string.h>
static struct { int on; double from, until; } S;
int said_pick(const SaidSub *l, int n, const char *const *want, int nw, int (*match)(const char *, const char *)) {
  for (int w = 0; w < nw; w++) { int at = -1, best = 0; if (!want[w] || !*want[w]) continue;
    for (int i = 0; i < n; i++) { if (!l[i].lang || !match(l[i].lang, want[w])) continue; int sc = (l[i].comm ? 0 : 32) + (l[i].forced ? 0 : 16) + (l[i].pics ? 0 : 8) + (l[i].ext ? 0 : 4) + (l[i].sdh ? 0 : 1); if (at < 0 || sc > best) { at = i; best = sc; } }
    if (at >= 0 && !l[at].comm && !l[at].forced) return l[at].ref; }
  return -1; }
void said_begin(double t, double from) { S.on = 1; S.from = from; S.until = t + 0.6; }
int said_on(void) { return S.on; }
int said_again(double t, double from) { if (!S.on) return 0; S.from = from; if (t + 0.6 > S.until) S.until = t + 0.6; return 1; }
int said_over(double t) { if (!S.on || (t < S.until && t > S.from - 15)) return 0; S.on = 0; return 1; }
void said_drop(void) { memset(&S, 0, sizeof S); }
