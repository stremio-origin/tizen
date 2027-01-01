#include "core/findline.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define ROW 600
static const char LAT[] = "aaaaaaaceeeeiiiidnooooo ouuuuytsaaaaaaaceeeeiiiidnooooo ouuuuyty" /* U+00C0 to U+00FF, then to U+017F */
  "aaaaaaccccccccddddeeeeeeeeeegggggggghhhhiiiiiiiiiiiijjkkkllllllllllnnnnnnnnnoooooooorrrrrrssssssssttttttuuuuuuuuuuuuwwyyyzzzzzzs";
/* a letter of UTF-8: its code, *p past it; a broken byte as a space */
static unsigned next(const char **p) { const unsigned char *s = (const unsigned char *)*p; int n = *s < 0x80 ? 0 : *s >= 0xf0 ? 3 : *s >= 0xe0 ? 2 : *s >= 0xc0 ? 1 : -1; if (n < 0) { (*p)++; return ' '; }
  unsigned c = n ? *s & (0x3f >> n) : *s; for (int i = 1; i <= n; i++) { if ((s[i] & 0xc0) != 0x80) { *p += i; return ' '; } c = c << 6 | (s[i] & 0x3f); } *p += n + 1; return c; }
static const char *tag_end(const char *p) { char z = *p == '<' ? '>' : *p == '{' ? '}' : 0; if (!z) return NULL; const char *e = strchr(p, z); return e && e - p < 200 ? e + 1 : NULL; } /* <i>, {\an8} */
void find_fold(const char *in, char *out, size_t cap) {
  size_t k = 0; if (!cap) return; if (cap < 3) { out[0] = 0; return; } out[k++] = ' ';
  while (*in && k + 5 < cap) { const char *e = tag_end(in); if (e) { in = e; continue; } if (*in == '\\' && (in[1] == 'N' || in[1] == 'n' || in[1] == 'h')) { in += 2; if (out[k - 1] != ' ') out[k++] = ' '; continue; }
    unsigned c = next(&in); if (c >= 0x300 && c < 0x370) continue;
    if (c < 0x80) c = c >= 'A' && c <= 'Z' ? c + 32 : (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ? c : ' '; else if (c < 0xc0) c = ' '; else if (c < 0x180) c = (unsigned char)LAT[c - 0xc0];
    else if (c >= 0x391 && c <= 0x3a9) c += 32; else if (c >= 0x410 && c <= 0x42f) c += 32; else if (c == 0x401 || c == 0x451) c = 0x435; else if (c >= 0x400 && c <= 0x40f) c += 80; else if ((c >= 0x2000 && c < 0x2070) || (c >= 0x2600 && c < 0x2700) || (c >= 0x3000 && c < 0x3040)) c = ' ';
    if (c == ' ') { if (out[k - 1] != ' ') out[k++] = ' '; } else if (c < 0x80) out[k++] = (char)c; else if (c < 0x800) { out[k++] = (char)(0xc0 | c >> 6); out[k++] = (char)(0x80 | (c & 63)); } else if (c < 0x10000) { out[k++] = (char)(0xe0 | c >> 12); out[k++] = (char)(0x80 | (c >> 6 & 63)); out[k++] = (char)(0x80 | (c & 63)); } }
  if (out[k - 1] != ' ' && k + 1 < cap) out[k++] = ' '; out[k] = 0; }
typedef struct { double s; int i; } Ord; static int by_time(const void *a, const void *b) { const Ord *x = a, *y = b; return x->s < y->s ? -1 : x->s > y->s ? 1 : x->i - y->i; }
void find_drop(FindText *f) { for (int i = 0; i < f->n; i++) { free(f->raw[i]); free(f->fold[i]); } free(f->s); free(f->raw); free(f->fold); memset(f, 0, sizeof *f); }
void find_take(FindText *f, const Cue *c, int n) {
  find_drop(f); if (n <= 0) return; Ord *o = malloc((size_t)n * sizeof *o); f->s = malloc((size_t)n * sizeof *f->s); f->raw = malloc((size_t)n * sizeof(char *)); f->fold = malloc((size_t)n * sizeof(char *)); if (!o || !f->s || !f->raw || !f->fold) { free(o); find_drop(f); return; }
  for (int i = 0; i < n; i++) o[i] = (Ord){ c[i].s, i }; qsort(o, (size_t)n, sizeof *o, by_time); char b[ROW];
  for (int i = 0; i < n; i++) { const Cue *q = &c[o[i].i]; if (!q->t) continue; find_fold(q->t, b, sizeof b); if (!b[1]) continue; if (f->n && q->s - f->s[f->n - 1] < 0.05 && !strcmp(b, f->fold[f->n - 1])) continue; /* (a line drawn in layers: once) */
    char *r = strdup(q->t), *d = strdup(b); if (!r || !d) { free(r); free(d); break; } f->s[f->n] = q->s; f->raw[f->n] = r; f->fold[f->n++] = d; }
  free(o); }
static void squeeze(const char *in, char *out) { while (*in) { if (*in != ' ') *out++ = *in; in++; } *out = 0; }
static int letters(const char *s) { int n = 0; for (; *s; s++) n += *s != ' ' && ((unsigned char)*s & 0xc0) != 0x80; return n; }
/* 3 the words in a row, 2 the same letters whatever the spaces (an apostrophe left out), 1 every word somewhere in it */
static int score(const char *line, const char *q, const char *qs, int nl) {
  if (strstr(line, q)) return 3; char b[2 * ROW]; squeeze(line, b); if (nl >= ((unsigned char)qs[0] >= 0xe3 ? 1 : 4) && strstr(b, qs)) return 2; /* (Chinese, Japanese, Korean: no spaces between the words) */
  char w[ROW]; int words = 0; for (const char *p = q + 1; *p;) { size_t k = strcspn(p, " "); w[0] = ' '; memcpy(w + 1, p, k); w[k + 1] = 0; if (!strstr(line, w)) return 0; words++; p += k; if (*p) p++; } return words > 1; }
static int better(const void *a, const void *b) { const FindHit *x = a, *y = b; return x->score != y->score ? y->score - x->score : x->at - y->at; }
int find_query(const FindText *f, const char *q, FindHit *out, int max) {
  char qf[ROW], qs[ROW]; find_fold(q, qf, sizeof qf); squeeze(qf, qs); int nl = letters(qf), n = 0; if (!qs[0] || (nl < 2 && (unsigned char)qs[0] < 0x80)) return 0; size_t l = strlen(qf); if (l > 1 && qf[l - 1] == ' ') qf[l - 1] = 0; /* (its last word may go on) */
  FindHit *h = malloc((size_t)(f->n + 1) * sizeof *h); if (!h) return 0;
  for (int i = 0; i < f->n; i++) { int s = score(f->fold[i], qf, qs, nl), two = 0; if (!s && i + 1 < f->n && f->s[i + 1] - f->s[i] < 7) { char b[2 * ROW]; snprintf(b, sizeof b, "%s%s", f->fold[i], f->fold[i + 1] + 1); s = score(b, qf, qs, nl); if (s && score(f->fold[i + 1], qf, qs, nl)) s = 0; two = s > 0; }
    if (s) h[n++] = (FindHit){ f->s[i], i, two, s }; }
  qsort(h, (size_t)n, sizeof *h, better); if (n > max) n = max; memcpy(out, h, (size_t)n * sizeof *h); free(h); return n; }
static size_t plain(const char *in, char *out, size_t k, size_t cap) { while (*in && k + 1 < cap) { const char *e = tag_end(in); if (e) { in = e; continue; } char c = *in++; if (c == '\\' && (*in == 'N' || *in == 'n' || *in == 'h')) { in++; c = ' '; } if ((unsigned char)c < 32) c = ' '; if (c == ' ' && (!k || out[k - 1] == ' ')) continue; out[k++] = c; } while (k && ((unsigned char)out[k - 1] & 0xc0) == 0x80 && *in) k--; if (k && (unsigned char)out[k - 1] >= 0xc0) k--; out[k] = 0; return k; }
void find_show(const FindText *f, const FindHit *h, char *out, size_t cap) { out[0] = 0; if (h->at < 0 || h->at >= f->n) return; size_t k = plain(f->raw[h->at], out, 0, cap); if (h->two && h->at + 1 < f->n && k + 2 < cap) { if (k && out[k - 1] != ' ') out[k++] = ' '; out[k] = 0; plain(f->raw[h->at + 1], out, k, cap); } }
