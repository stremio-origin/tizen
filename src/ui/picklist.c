#include "ui/picklist.h"
#include <string.h>

static void fill(PickList *p) { p->ns = 0; for (int i = 0; i < p->n; i++) if (!p->g || p->grp[i] == p->g) p->shown[p->ns++] = (short)i; }
int pl_first_of(const PickList *p, int g) { for (int i = 0; i < p->n; i++) if (p->grp[i] == g) return i; return -1; }
void pl_init(PickList *p, const char *(*group)(int, void *), void *ud, int n, int cols, int cur) {
  memset(p, 0, sizeof *p); p->n = n < 0 ? 0 : n > PL_MAX ? PL_MAX : n; p->cols = cols < 1 ? 1 : cols;
  if (group) for (int i = 0; i < p->n; i++) { const char *a = group(i, ud); int g = 1; if (!a) a = "";
    for (; g <= p->ng; g++) { const char *b = group(pl_first_of(p, g), ud); if (!strcmp(a, b ? b : "")) break; }
    if (g > p->ng) { if (p->ng == PL_GROUPS) g = 0; else p->ng = g; } /* (more addons than that: the rest under all of them only) */
    p->grp[i] = (short)g; if (g) p->count[g]++; }
  p->count[0] = p->n; p->side = p->ng > 1; fill(p); if (cur >= 0 && cur < p->ns) p->at = cur; }
int pl_choice(const PickList *p) { return p->at >= 0 && p->at < p->ns ? p->shown[p->at] : -1; }
void pl_point(PickList *p, int c) { for (int i = 0; i < p->ns; i++) if (p->shown[i] == c) { p->at = i; p->inSide = 0; } }
void pl_group(PickList *p, int g) { if (g < 0 || g > p->ng || g == p->g) return; int was = pl_choice(p); p->g = g; fill(p); p->at = 0; for (int i = 0; i < p->ns; i++) if (p->shown[i] == was) p->at = i; }
int pl_move(PickList *p, int dx, int dy) {
  if (p->inSide) {
    if (dy) { int g = p->g + dy; if (g < 0 || g > p->ng) return 0; pl_group(p, g); return 1; }
    if (dx > 0 && p->ns) { p->inSide = 0; return 1; }
    return 0; }
  if (!p->ns) return 0;
  int c = p->at % p->cols, t;
  if (dx) { if (dx < 0 && c == 0) { if (!p->side) return 0; p->inSide = 1; return 1; }
    t = p->at + dx; if (t >= p->ns || (dx > 0 && c == p->cols - 1)) return 0; p->at = t; return 1; }
  t = p->at + dy * p->cols; if (t < 0) return 0;
  if (t >= p->ns) { if (p->at / p->cols == (p->ns - 1) / p->cols) return 0; t = p->ns - 1; } /* (a last line shorter than this one: its last) */
  p->at = t; return 1; }
float pl_scroll(float cur, int line, int lines, float view) {
  float mx = lines > view ? lines - view : 0, lo = line + 1 < lines ? line + 2 - view : line + 1 - view, hi = line > 0 ? line - 1.0f : 0; /* (a line of the next ones, and of the ones before, always in sight) */
  if (cur < lo) cur = lo; if (cur > hi) cur = hi;
  return cur < 0 ? 0 : cur > mx ? mx : cur; }
