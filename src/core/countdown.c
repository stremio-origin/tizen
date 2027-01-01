#include "core/countdown.h"
#include "core/i18n.h"
#include "core/stremio.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

int air_time(const char *s, double *at) {
  *at = 0; if (!s || !*s) return AIR_NONE; struct tm t; memset(&t, 0, sizeof t);
  int n = sscanf(s, "%d-%d-%dT%d:%d:%d", &t.tm_year, &t.tm_mon, &t.tm_mday, &t.tm_hour, &t.tm_min, &t.tm_sec);
  if (n < 3 || t.tm_year < 1900 || t.tm_mon < 1 || t.tm_mon > 12 || t.tm_mday < 1 || t.tm_mday > 31) return AIR_NONE;
  t.tm_year -= 1900; t.tm_mon--; double r = (double)timegm(&t);
  if (n < 5 || (!t.tm_hour && !t.tm_min && !t.tm_sec)) { *at = r; return AIR_DAY; } /* (a day: the one written, whatever zone follows it) */
  const char *c = strchr(s, 'T'), *z = c ? strpbrk(c, "+-") : NULL; int h = 0, m = 0; /* (a zone of its own, "+02:00") */
  if (z && sscanf(z + 1, "%2d:%2d", &h, &m) >= 1) r -= (*z == '-' ? -1 : 1) * (h * 3600.0 + m * 60.0);
  *at = r; return AIR_AT;
}
static struct tm day_of(double at, int kind) { time_t x = (time_t)at; struct tm t; if (kind == AIR_AT) localtime_r(&x, &t); else gmtime_r(&x, &t); return t; }
static double noon(struct tm t) { struct tm n; memset(&n, 0, sizeof n); n.tm_year = t.tm_year; n.tm_mon = t.tm_mon; n.tm_mday = t.tm_mday; n.tm_hour = 12; return (double)timegm(&n); }
int air_ymd(double at, int kind) { struct tm t = day_of(at, kind); return (t.tm_year + 1900) * 10000 + (t.tm_mon + 1) * 100 + t.tm_mday; }
int air_days(double at, int kind, double now) { double d = (noon(day_of(at, kind)) - noon(day_of(now, AIR_AT))) / 86400; return (int)(d < 0 ? d - 0.5 : d + 0.5); }
int air_coming(double at, int kind, double now) { return kind == AIR_AT ? at > now : kind == AIR_DAY && air_days(at, kind, now) >= 0; }
void air_in(double at, int kind, double now, int secs, char *out, size_t cap) {
  if (cap) out[0] = 0; if (!cap || !air_coming(at, kind, now)) return;
  char a[12], b[12], t[64]; int days = air_days(at, kind, now);
  if (kind == AIR_DAY || at - now >= 7 * 86400.0) { snprintf(a, sizeof a, "%d", days); snprintf(out, cap, "%s", days <= 0 ? T("Today") : days == 1 ? T("Tomorrow") : T1("In {n} days", "n", a)); return; } /* (far off: the hours say nothing) */
  int s = (int)(at - now);
  if (s >= 86400) { snprintf(a, sizeof a, "%d", s / 86400); snprintf(b, sizeof b, "%d", s % 86400 / 3600); snprintf(t, sizeof t, "%s", T2("{d}d {h}h", "d", a, "h", b)); }
  else if (s >= 3600) sb_fmt_runtime(s / 60, t, sizeof t);
  else if (secs) { snprintf(a, sizeof a, "%d", s / 60); snprintf(b, sizeof b, "%02d", s % 60); snprintf(t, sizeof t, "%s", T2("{m}min {s}s", "m", a, "s", b)); }
  else sb_fmt_runtime(s < 60 ? 1 : s / 60, t, sizeof t);
  snprintf(out, cap, "%s", T1("In {t}", "t", t));
}
