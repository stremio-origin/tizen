#include "screens/sub2.h"
#include "core/subs.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static struct { int kind, n, loading, retry; unsigned tok; char lang[24], url[SB_SUB_URL]; Cue *c; int nc; void (*failed)(void); } Q;

void sub2_off(void) { subs_free(Q.c, Q.nc); Q.c = NULL; Q.nc = 0; Q.kind = SUB2_OFF; Q.loading = Q.retry = 0; Q.tok++; Q.url[0] = Q.lang[0] = 0; }
void sub2_reset(void) { sub2_off(); }
void sub2_emb(int n, const char *lang) { sub2_off(); Q.kind = SUB2_EMB; Q.n = n; snprintf(Q.lang, sizeof Q.lang, "%s", lang ? lang : ""); fprintf(stderr, "[subs] second: the file's #%d\n", n); }
static void on_cues(int st, Cue *c, int n, void *ud) {
  if ((unsigned)(uintptr_t)ud != Q.tok || Q.kind != SUB2_EXT) { subs_free(c, n); return; } /* another choice since */
  if (n > 0) { Q.c = c; Q.nc = n; Q.loading = 0; fprintf(stderr, "[subs] second: %d lines read\n", n); return; }
  subs_free(c, n); if (st <= 0 && !Q.retry) { Q.retry = 1; subs_load_lang(Q.url, Q.lang, on_cues, ud); return; } /* (one network hiccup) */
  fprintf(stderr, "[subs] second: failed (HTTP %d)\n", st); void (*f)(void) = Q.failed; sub2_off(); if (f) f(); }
void sub2_ext(const char *url, const char *lang, void (*failed)(void)) {
  sub2_off(); Q.kind = SUB2_EXT; Q.loading = 1; Q.failed = failed; snprintf(Q.url, sizeof Q.url, "%s", url); snprintf(Q.lang, sizeof Q.lang, "%s", lang ? lang : "");
  fprintf(stderr, "[subs] second: a downloaded one\n"); subs_load_lang(Q.url, Q.lang, on_cues, (void *)(uintptr_t)Q.tok); }
int sub2_kind(void) { return Q.kind; }
int sub2_is_emb(int n) { return Q.kind == SUB2_EMB && Q.n == n; }
int sub2_is_url(const char *u) { return Q.kind == SUB2_EXT && !strcmp(u, Q.url); }
const char *sub2_lang(void) { return Q.lang; }
int sub2_loading(void) { return Q.loading; }

static int put(char *buf, size_t cap, size_t *used, const char *t, char **lp, int k, int max) { /* a cue's lines, added */
  while (*t && k < max) { size_t l = strcspn(t, "\r\n"), a = 0; while (a < l && t[a] == ' ') a++;
    if (l > a) { if (*used + (l - a) + 1 > cap) break; lp[k] = buf + *used; memcpy(lp[k], t + a, l - a); lp[k][l - a] = 0; *used += l - a + 1; k++; }
    t += l; while (*t == '\r' || *t == '\n') t++; }
  return k; }
int sub2_lines(MkvSession *m, double te, double tx, char *buf, size_t cap, char **lp, int max) {
  size_t used = 0; int k = 0; if (max > 4) max = 4;
  if (Q.kind == SUB2_EMB && m) { MkvLine l[8]; static char tb[4096]; int n = mkv_lines_at(m, Q.n, te, l, 8, tb, sizeof tb);
    for (int i = 0; i < n; i++) if (!(l[i].x >= 0 && l[i].y >= 0) && l[i].an < 4) k = put(buf, cap, &used, l[i].t, lp, k, max); }
  else if (Q.kind == SUB2_EXT) for (int i = 0; i < Q.nc && k < max; i++) if (tx >= Q.c[i].s && tx <= Q.c[i].e) k = put(buf, cap, &used, Q.c[i].t, lp, k, max);
  return k; }
