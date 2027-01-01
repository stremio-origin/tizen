#include "ui/phonetype.h"
#include "core/app.h"
#include "core/httpd.h"
#include "core/i18n.h"
#include "ui/gfx.h"
#include "ui/qr.h"
#include "ui/text.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>
static int link_(const char *s) { while (*s == ' ') s++; return !strncasecmp(s, "http://", 7) || !strncasecmp(s, "https://", 8) || !strncasecmp(s, "magnet:", 7); }
void phonetype_open(PhoneType *p) { memset(p, 0, sizeof *p); p->askAt = p->readAt = -100; }
int phonetype_tick(PhoneType *p, char *out, size_t cap) {
  double now = app_now();
  if (!p->ok) { if (now - p->askAt < 2.5) return 0; p->askAt = p->keepAt = now; if (!(p->ok = httpd_url("", p->url, sizeof p->url))) return 0; } /* (no address yet: again in a moment) */
  else if (now - p->keepAt > 20) { char u[300]; p->keepAt = now; if (httpd_url("", u, sizeof u)) snprintf(p->url, sizeof p->url, "%s", u); } /* (the server kept up, the code following the TV's address) */
  if (now - p->readAt < 0.5) return 0; p->readAt = now; httpd_plain();
  char t[2100] = ""; int sq = httpd_typed(p->known ? p->seq : 0, t, sizeof t); if (!p->known) { p->known = 1; p->seq = sq; return 0; }
  if (sq <= p->seq) return 0; p->seq = sq; if (link_(t) || !cap) return 0;
  size_t n = strlen(t); if (n >= cap) { n = cap - 1; while (n && ((unsigned char)t[n] & 0xc0) == 0x80) n--; } memcpy(out, t, n); out[n] = 0; return 1; } /* (cut between letters, never in one) */
void phonetype_draw(const PhoneType *p, float x, float y, float w) {
  if (!p->ok) return; int rtl = app_rtl(), al = rtl ? ALIGN_RIGHT : ALIGN_LEFT; const float Q = PHONETYPE_H; if (!qr_draw(p->url, rtl ? x + w - Q : x, y, Q, 14, 8)) return;
  float tx = rtl ? x + w - Q - 24 : x + Q + 24, tw = w - Q - 24; const char *s = T("Scan with your phone's camera, then type there"); int n = text_wrap_count(s, tw, 3, 22, 500, 0); float h = 36 + n * 30.0f, ty = y + (Q - h) / 2;
  text_draw(T("Type on your phone"), tx, ty, 25, 700, WHITE_A(235), 0, tw, al); text_draw_wrapped(s, tx, ty + 36, tw, 3, 22, 500, WHITE_A(170), 0, ALIGN_START, 30); }
