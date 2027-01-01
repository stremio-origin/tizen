#include "core/speakers.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
static int letter(unsigned char c) { return isalpha(c) || c >= 0x80; }
static const char *skip(const char *p) { for (;;) { while (*p == ' ' || *p == '-' || *p == '\t' || *p == '"') p++; if (!strncmp(p, "\xe2\x80\x93", 3) || !strncmp(p, "\xe2\x80\x94", 3)) { p += 3; continue; } if (*p == '<') { const char *e = strchr(p, '>'); if (e) { p = e + 1; continue; } } if (*p == '{') { const char *e = strchr(p, '}'); if (e) { p = e + 1; continue; } } return p; } }
static int name_ok(const char *a, size_t n, char *out, int cap) { while (n && a[n - 1] == ' ') n--; int l = 0; if (n < 2 || n > 34 || (int)n >= cap) return 0;
  for (size_t i = 0; i < n; i++) { unsigned char c = (unsigned char)a[i]; if (letter(c)) l++; else if (!strchr(" .'-#", c) && !isdigit(c)) return 0; } if (l < 2) return 0; memcpy(out, a, n); out[n] = 0; return 1; }
int speaker_of(const char *line, char *out, int cap) {
  const char *p = skip(line), *e; if (*p == '[' || *p == '(') { char z = *p == '[' ? ']' : ')'; e = strchr(p, z); if (!e) return 0; const char *r = e + 1; if (*r == ':') r++; while (*r == ' ') r++; if (!*r || *r == '\n') return 0; return name_ok(p + 1, (size_t)(e - p - 1), out, cap); } /* (alone on its line it is a noise, not someone) */
  e = strpbrk(p, ":\n"); if (!e || *e != ':' || !(e[1] == ' ' || e[1] == '\n' || !e[1])) return 0;
  const char *b = memchr(p, '(', (size_t)(e - p)); if (b && b > p) { if (!name_ok(p, (size_t)(b - p), out, cap)) return 0; } else if (!name_ok(p, (size_t)(e - p), out, cap)) return 0; /* ("MARIO (whispering):") */
  for (const char *c = out; *c; c++) if (islower((unsigned char)*c)) return 0; /* (in capitals: "He said: no" is no name) */
  return 1; }
void speakers_add(Speakers *s, const char *lines, double at) {
  char nm[40]; for (const char *p = lines; p && *p; p = strchr(p, '\n'), p = p ? p + 1 : p) { if (!speaker_of(p, nm, sizeof nm)) continue; int i = 0; while (i < s->n && strcasecmp(s->s[i].name, nm)) i++;
    if (i == s->n) { if (s->n < SPK_MAX) s->n++; else { i = 0; for (int k = 1; k < s->n; k++) if (s->s[k].at < s->s[i].at) i = k; } snprintf(s->s[i].name, sizeof s->s[i].name, "%s", nm); s->s[i].at = at; } else if (at > s->s[i].at) s->s[i].at = at; } }
static int next_word(const char **p, char *w, int cap) { const char *s = *p; while (*s && !letter((unsigned char)*s) && !isdigit((unsigned char)*s)) s++; int n = 0; while (*s && (letter((unsigned char)*s) || isdigit((unsigned char)*s) || *s == '\'')) { if (n + 1 < cap) w[n++] = *s; s++; } w[n] = 0; *p = s; return n; }
static int plain(const char *w) { static const char *const W[] = { "mr", "mrs", "ms", "miss", "dr", "sir", "the", "of", "and", "man", "woman", "boy", "girl", "doctor", "officer", "agent", "captain", "young", "old", "voice", "self", "guard", "nurse", "detective", "king", "queen", "uncle", "aunt", "all", "both", "lord", "lady", "professor", "signor", "signora", "uomo", "donna", "il", "la", "di" }; for (size_t i = 0; i < sizeof W / sizeof *W; i++) if (!strcasecmp(W[i], w)) return 1; return strlen(w) < 2 || isdigit((unsigned char)*w); }
int speaker_is(const char *sp, const char *role) {
  if (!*sp || !*role) return 0; if (!strcasecmp(sp, role)) return 1; char a[40], b[64]; const char *p = sp; int any = 0;
  while (next_word(&p, a, sizeof a)) { if (plain(a)) continue; any = 1; int hit = 0; const char *q = role; while (!hit && next_word(&q, b, sizeof b)) hit = !strcasecmp(a, b); if (!hit) return 0; } return any; } /* (every word that names someone is in the part's name) */
double speakers_last(const Speakers *s, const char *role) { double t = -1; for (int i = 0; i < s->n; i++) if (s->s[i].at > t && speaker_is(s->s[i].name, role)) t = s->s[i].at; return t; }
