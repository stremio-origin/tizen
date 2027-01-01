#include "core/linestep.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define ROW 400
/* the words alone: no tags, no "[a door]", no "(sighs)"; "" when nobody says anything */
static void words(const char *in, char *o, size_t cap) {
  size_t n = 0; int sp = 1, say = 0;
  for (const char *p = in; *p && n + 5 < cap;) {
    char close = *p == '<' ? '>' : *p == '{' ? '}' : *p == '[' ? ']' : *p == '(' ? ')' : 0; if (close) { const char *q = strchr(p, close); if (q) { p = q + 1; continue; } }
    if (!strncmp(p, "\xe2\x99\xaa", 3) || !strncmp(p, "\xe2\x99\xab", 3) || !strncmp(p, "\xe2\x99\xac", 3)) { p += 3; continue; }
    if (*p == '\\' && (p[1] == 'N' || p[1] == 'n' || p[1] == 'h')) { if (!sp) o[n++] = ' '; sp = 1; p += 2; continue; }
    if (isspace((unsigned char)*p)) { if (!sp) o[n++] = ' '; sp = 1; p++; continue; }
    unsigned char c = (unsigned char)*p; if (isalnum(c) || (c >= 0xc3 && c != 0xe2)) say = 1; /* (dashes, dots and quotes alone say nothing) */ sp = 0; o[n++] = *p++; while (((unsigned char)*p & 0xc0) == 0x80 && n + 2 < cap) o[n++] = *p++; }
  while (n && o[n - 1] == ' ') n--; o[say ? n : 0] = 0; }
typedef struct { double s; int i; } Ord;
static int by_time(const void *a, const void *b) { const Ord *x = a, *y = b; return x->s < y->s ? -1 : x->s > y->s ? 1 : x->i - y->i; }
void step_drop(StepText *x) { for (int i = 0; i < x->n; i++) free(x->l[i].t); free(x->l); memset(x, 0, sizeof *x); }
void step_take(StepText *x, const Cue *c, int n) {
  step_drop(x); if (n <= 0 || !c) return; Ord *o = malloc((size_t)n * sizeof *o); x->l = malloc((size_t)n * sizeof *x->l); if (!o || !x->l) { free(o); step_drop(x); return; }
  for (int i = 0; i < n; i++) o[i] = (Ord){ c[i].s, i }; qsort(o, (size_t)n, sizeof *o, by_time); char b[ROW];
  for (int i = 0; i < n; i++) { const Cue *q = &c[o[i].i]; if (!q->t) continue; words(q->t, b, sizeof b); if (!b[0]) continue; StepLine *p = x->n ? &x->l[x->n - 1] : NULL;
    if (p && !strcmp(p->t, b) && q->s - p->e < 0.3) { if (q->e > p->e) p->e = q->e; continue; } /* (drawn in layers, or redrawn as it goes: one) */
    if (p && q->s - p->s < 0.25) { char j[2 * ROW + 2]; snprintf(j, sizeof j, "%s %s", p->t, b); char *t = strdup(j); if (t) { free(p->t); p->t = t; } if (q->e > p->e) p->e = q->e; continue; } /* (two at once: one stop) */
    char *t = strdup(b); if (!t) break; x->l[x->n++] = (StepLine){ q->s, q->e, t }; }
  free(o); }
int step_at(const StepText *x, double t) { int lo = 0, hi = x->n; while (lo < hi) { int m = (lo + hi) / 2; if (x->l[m].s <= t + STEP_LEAD + 0.05) lo = m + 1; else hi = m; } return lo - 1; }
int step_go(const StepText *x, double t, int held, int dir) {
  if (!x->n) return -1; if (held >= 0 && held < x->n) { int i = held + dir; return i >= 0 && i < x->n ? i : -1; }
  int i = step_at(x, t); if (dir > 0) return i + 1 < x->n ? i + 1 : -1; if (i < 0) return -1; return t - x->l[i].s > STEP_AGAIN || !i ? i : i - 1; }
