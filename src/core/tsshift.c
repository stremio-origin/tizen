#include "core/tsshift.h"
#include <math.h>
#include <string.h>
void tsshift_init(TsShift *t, double s) { memset(t, 0, sizeof *t); t->by = llround(s * 90000); }
static void stamp(unsigned char *p, long long by) { /* a PES time: 33 bits over five bytes, with their marker bits */
  long long v = (long long)(p[0] >> 1 & 7) << 30 | (long long)p[1] << 22 | (long long)(p[2] >> 1) << 15 | (long long)p[3] << 7 | p[4] >> 1;
  v = (v + by) & 0x1ffffffffLL;
  p[0] = (unsigned char)((p[0] & 0xf1) | (v >> 30 & 7) << 1); p[1] = (unsigned char)(v >> 22); p[2] = (unsigned char)((v >> 15 & 0x7f) << 1 | 1); p[3] = (unsigned char)(v >> 7); p[4] = (unsigned char)((v & 0x7f) << 1 | 1); }
static void packet(unsigned char *p, long long by) {
  if (p[0] != 0x47 || !(p[1] & 0x40) || !(p[3] & 0x10)) return; /* (not the start of a piece, or no payload) */
  int at = 4; if (p[3] & 0x20) at += 1 + p[4]; if (at + 14 > 188) return;
  unsigned char *q = p + at; if (q[0] || q[1] || q[2] != 1) return; /* (a table) */
  int id = q[3]; if (!((id >= 0xc0 && id <= 0xdf) || id == 0xbd || id == 0xfd)) return; /* MPEG and AAC sound; AC3, DTS and TrueHD are private or extended streams. The picture (0xe0 on) stays */
  int f = q[7] >> 6; if (f & 2) stamp(q + 9, by); if (f == 3 && at + 19 <= 188) stamp(q + 14, by); }
int tsshift_feed(TsShift *t, const unsigned char *in, int n, unsigned char *out) {
  memcpy(out, t->part, (size_t)t->n); memcpy(out + t->n, in, (size_t)n); int k = t->n + n, whole = k / 188 * 188;
  if (t->by) for (int i = 0; i < whole; i += 188) packet(out + i, t->by);
  t->n = k - whole; memcpy(t->part, out + whole, (size_t)t->n); return whole; }
