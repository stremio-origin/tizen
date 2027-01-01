/* Discover's folders (core/folders.h). The wall: sections of tiles; a folder made from the catalogs wears the backdrop of
   its first title over a colour of its own, one made in an addon its own picture. Few requests: two covers at a time, for
   the tiles in view only. "All catalogs", by the first section, is the page with every catalog and its filters.
   An open folder: the folders in it as a row of tiles, then a row for each catalog, asked for as it comes near; a folder
   of one catalog shows it as a grid. Behind it, the backdrop of the title the highlight rests on, as on Home.
   Back: the folder it is in, then the wall, as they were left. */
#include "screens/folders.h"
#include "core/addons.h"
#include "core/folders.h"
#include "core/hit.h"
#include "core/i18n.h"
#include "core/keys.h"
#include "core/taste.h"
#include "ui/gfx.h"
#include "ui/glass.h"
#include "ui/img.h"
#include "ui/platlogo.h"
#include "ui/text.h"
#include "ui/widgets.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define X0 62.0f
#define VW (SB_W - 2 * X0)
#define TGAP 22.0f
#define TITLE_H 54.0f
#define CAP_H 40.0f
#define WTOP 128.0f          /* the wall's top, clear of the bar */

/* ---- a tile ---- */
static float mir(float x, float w) { return app_rtl() ? SB_W - x - w : x; }
static float shape_h(int shape, float w) { return shape == 1 ? w * 9 / 16 : shape == 2 ? w : w * 1.5f; }
static void tile_draw(const Fold *f, const char *cover, float x, float y, float w, float h, int own) { /* own: its own picture, its name under it */
  float r = CARD_R; const char *art = f->art[0] ? f->art : cover && *cover ? cover : f->bg;
  gfx_rrect_v(x, y, w, h, r, col_mix(f->tint, 0xffffffffu, 0.10f) | 0xff000000u, col_mix(f->tint, 0xff000000u, 0.55f) | 0xff000000u);
  GLuint t = *art && !img_shaped_failed(art, (int)w, (int)h, r, 1) ? img_get_shaped(art, (int)w, (int)h, r, 1) : 0;
  if (t && f->art[0]) ph_picture(t, x, y, w, h, r, WHITE_A(255));
  else if (t) { ph_picture(t, x, y, w, h, r, WHITE_A(200)); gfx_rrect_v(x, y, w, h, r, col_alpha(f->tint, 0.30f), col_alpha(col_mix(f->tint, 0xff000000u, 0.62f), 0.93f)); }
  gfx_ring(x, y, w, h, r, 1, WHITE_A(24)); int rtl = app_rtl(); if (f->plat && plat_tiles() == PLT_CORNER) plat_corner(f->plat, f->tint, x, y, w, h);
  if (own && f->art[0]) text_draw(f->name, rtl ? x + w - 4 : x + 4, y + h + 9, 23, 600, WHITE_A(205), 0, w - 8, ALIGN_START);
  if (!f->art[0]) { int px = w < 240 ? 26 : 31; float lh = px * 1.2f, pad = 18; const char *nm = T(f->name); int n = text_wrap_count(nm, w - 2 * pad, 2, px, 800, -0.3f); if (n < 1) n = 1;
    text_draw_wrapped(nm, rtl ? x + w - pad : x + pad, y + h - 14 - n * lh, w - 2 * pad, 2, px, 800, WHITE_A(250), -0.3f, ALIGN_START, lh); } }

/* ---- the wall ---- */
typedef struct { int st, tries; char id[SB_ID], art[512], mid[512]; } Cover; /* st: 0 not asked, 1 on its way, 2 had, 3 none */
typedef struct { int sec, first, n, shape, cap; float y, w, h; } WRow;
#define MAXR 300
static struct { int up, sec, idx, pill, nr, ncov, flying, still; unsigned gen; FoldSec *s; int ns; int base[64]; WRow row[MAXR]; float ty[64], total; Cover *cov; Tween sy; Nudge nudge; Timer1 fade; double sigAt; float px, pw; } W; /* pill: on All catalogs */

/* a service's logo opening over its tile: each time the highlight comes on it, once; it goes as the highlight leaves */
static int row_at(int sec, int idx);
static struct { int on, off; Timer1 play, leave; float wasT; } P = { .on = -1, .off = -1 };
static void play_tick(float dt) {
  int r = topNav.active || W.pill || plat_tiles() != PLT_PLAY ? -1 : row_at(W.sec, W.idx), k = r >= 0 && W.s[W.sec].f[W.idx].plat ? W.sec * 4096 + W.idx : -1;
  timer_tick(&P.play, dt); timer_tick(&P.leave, dt); if (k == P.on) return;
  if (P.on >= 0) { P.off = P.on; P.wasT = timer_x(&P.play); timer_start(&P.leave, 0.28f); }
  P.on = k; if (k == P.off) P.off = -1; if (k >= 0) timer_start(&P.play, PLAT_PLAY_S); else P.play.on = 0; }
static void play_draw(const Fold *f, int k, float x, float y, float w, float h) {
  if (!f->plat) return; if (k == P.on) plat_play(f->plat, f->tint, x, y, w, h, CARD_R, timer_x(&P.play), 1);
  else if (k == P.off && P.leave.on) plat_play(f->plat, f->tint, x, y, w, h, CARD_R, P.wasT, 1 - timer_x(&P.leave)); }

static int sec_shape(const FoldSec *s) { int k[3] = { 0 }; for (int i = 0; i < s->n; i++) k[s->f[i].shape == 1 ? 1 : s->f[i].shape == 2 ? 2 : 0]++; return k[1] >= k[0] && k[1] >= k[2] ? 1 : k[2] > k[0] ? 2 : 0; }
static void wall_layout(void) {
  float y = 0; W.nr = 0;
  for (int i = 0; i < W.ns; i++) { FoldSec *s = &W.s[i]; int wait = s->kind == FS_COLL && s->asked < 2; W.ty[i] = -1; if (!s->n && !wait) continue;
    int shape = s->n ? sec_shape(s) : 1, cols = shape == 1 ? 6 : 8, cap = s->kind == FS_COLL; float w = (VW - (cols - 1) * TGAP) / cols, h = shape_h(shape, w); W.ty[i] = y; y += TITLE_H;
    for (int k = 0; k < (s->n ? s->n : 1) && W.nr < MAXR; k += cols) { WRow *r = &W.row[W.nr++]; r->sec = i; r->first = k; r->n = s->n - k < cols ? s->n - k : cols; r->shape = shape; r->cap = cap; r->y = y; r->w = w; r->h = h; y += h + TGAP + (cap ? CAP_H : 0); }
    y += 20; }
  W.total = y; }
static int row_at(int sec, int idx) { for (int i = 0; i < W.nr; i++) if (W.row[i].sec == sec && W.row[i].n && idx >= W.row[i].first && idx < W.row[i].first + W.row[i].n) return i; return -1; }
static int row_step(int i, int d) { for (i += d; i >= 0 && i < W.nr; i += d) if (W.row[i].n) return i; return -1; } /* (a section on its way holds no focus) */
static void wall_settle(void) { if (row_at(W.sec, W.idx) >= 0) return; int same = -1; for (int i = 0; i < W.nr; i++) if (W.row[i].sec == W.sec && W.row[i].n) same = i;
  int r = same >= 0 ? same : row_step(-1, 1); if (r < 0) { W.sec = W.idx = 0; return; } W.sec = W.row[r].sec; W.idx = same >= 0 ? W.row[r].first + W.row[r].n - 1 : W.row[r].first; }
static void on_coll(ItemList *l, int cached, void *ud) { (void)cached; uintptr_t u = (uintptr_t)ud; int i = (int)(u & 63);
  if ((u >> 6) != (W.gen & 0xffffff) || i >= W.ns) { itemlist_free(l); return; }
  if (l->n || W.s[i].asked < 2) { int first = !W.s[i].n; fold_fill(&W.s[i], l); if (first) timer_start(&W.fade, 0.3f); } W.s[i].asked = 2; itemlist_free(l); wall_layout(); if (W.still) W.sec = W.idx = -1; wall_settle(); } /* (nobody has moved yet: the first tile, now that it is here) */
static void wall_make(void) {
  static unsigned fg; folds_refresh(); if (fg == folds_gen() && W.up) return; fg = folds_gen(); /* (made again by whoever asks first: never on with what was freed) */ W.up = 1; P.on = P.off = -1; W.still = 1; W.gen++; W.flying = 0; W.s = folds(&W.ns); if (W.ns > 64) W.ns = 64; int n = 0;
  for (int i = 0; i < W.ns; i++) { W.base[i] = W.s[i].kind == FS_COLL ? -1 : n; if (W.s[i].kind != FS_COLL) n += W.s[i].n; }
  free(W.cov); W.cov = calloc((size_t)(n ? n : 1), sizeof *W.cov); W.ncov = W.cov ? n : 0; wall_layout(); wall_settle();
  for (int i = 0; i < W.ns; i++) if (W.s[i].kind == FS_COLL && !W.s[i].asked) { static CatalogDef d; W.s[i].asked = 1; void *ud = (void *)(uintptr_t)(((uintptr_t)(W.gen & 0xffffff) << 6) | (uintptr_t)i);
      if (sb_disc_def_at(W.s[i].ai, W.s[i].ci, "", &d)) sb_catalog_url(d.url, d.type, 100, on_coll, ud); else W.s[i].asked = 2; } }
static Cover *cover_of(int sec, int idx) { int k = W.base[sec] < 0 ? -1 : W.base[sec] + idx; return k >= 0 && k < W.ncov ? &W.cov[k] : NULL; }
static void on_cover(ItemList *l, int cached, void *ud) { (void)cached; uintptr_t u = (uintptr_t)ud; int k = (int)(u & 4095);
  if ((u >> 12) != (W.gen & 0x3ffff) || k >= W.ncov || W.cov[k].st != 1) { itemlist_free(l); return; } /* (another wall, or the kept copy gave it one already) */
  Cover *c = &W.cov[k]; if (W.flying > 0) W.flying--; char b[512]; int got = -1;
  for (int pass = 0; pass < 2 && got < 0; pass++) for (int i = 0; i < l->n && got < 0; i++) { const Item *it = &l->items[i]; sb_bg_small(it, b, sizeof b); if (!b[0] || taste_hidden(it->id)) continue;
      int used = 0; for (int q = 0; q < W.ncov && !pass && !used; q++) used = W.cov[q].st == 2 && !strcmp(W.cov[q].id, it->id); if (!used) got = i; } /* (no two folders with the same picture while there is another) */
  if (got >= 0) { const Item *it = &l->items[got]; snprintf(c->id, sizeof c->id, "%s", it->id); sb_bg_small(it, c->art, sizeof c->art); sb_bg_mid(it, c->mid, sizeof c->mid); c->st = 2; }
  else c->st = ++c->tries < 3 ? 0 : 3; /* its next catalog, up to three */
  itemlist_free(l); }
static void covers_pump(void) {
  if (W.flying >= 2 || W.ncov > 4096) return; float a = W.sy.to, b = a + SB_H - WTOP;
  for (int i = 0; i < W.nr && W.flying < 2; i++) { WRow *r = &W.row[i]; if (W.base[r->sec] < 0 || r->y + r->h < a || r->y > b) continue;
    for (int k = r->first; k < r->first + r->n && W.flying < 2; k++) { Cover *c = cover_of(r->sec, k); const Fold *f = &W.s[r->sec].f[k]; if (!c || c->st) continue; static CatalogDef d;
      if (c->tries >= f->n || !sb_disc_def_at(f->src[c->tries].ai, f->src[c->tries].ci, f->src[c->tries].genre, &d)) { c->st = 3; continue; }
      c->st = 1; W.flying++; sb_catalog(&d, on_cover, (void *)(uintptr_t)(((uintptr_t)(W.gen & 0x3ffff) << 12) | (uintptr_t)(W.base[r->sec] + k))); } } }
static void wall_enter(const void *p) { (void)p; P.on = P.off = -1; wall_make(); timer_start(&W.fade, 0.3f); W.sigAt = app_now(); }
static float col_x(const WRow *r, int c) { return X0 + c * (r->w + TGAP); }
static void wall_open(void) { int ri = row_at(W.sec, W.idx); if (ri < 0) return; Fold f; fold_copy(&f, &W.s[W.sec].f[W.idx]); Cover *c = cover_of(W.sec, W.idx); if (c && c->st == 2 && !f.bg[0]) snprintf(f.bg, sizeof f.bg, "%s", c->mid); app_go(SCR_FOLDER, &f, 0); fold_free(&f); }
static int wall_key(int k) {
  W.still = 0;
  int r = row_at(W.sec, W.idx);
  if (W.pill) { if (k == K_UP) topnav_focus(); else if (k == K_DOWN) { if (r >= 0) W.pill = 0; } else if (k == K_OK) app_go(SCR_DISC, NULL, 0); else if (k == K_BACK) return 0; else nudge_start(&W.nudge, k); return 1; }
  if (k == K_BACK) { int f = row_step(-1, 1); if (r <= f || f < 0) return 0; W.sec = W.row[f].sec; W.idx = W.row[f].first; return 1; } /* scrolled down: its top first, then the bar */
  if (r < 0) { if (k == K_UP) W.pill = 1; return 1; }
  WRow *w = &W.row[r]; int c = W.idx - w->first;
  if (k == K_RIGHT) { if (c + 1 < w->n) W.idx++; else nudge_start(&W.nudge, k); }
  else if (k == K_LEFT) { if (c > 0) W.idx--; else nudge_start(&W.nudge, k); }
  else if (k == K_UP || k == K_DOWN) { int to = row_step(r, k == K_UP ? -1 : 1); if (to < 0) { if (k == K_UP) W.pill = 1; else nudge_start(&W.nudge, k); return 1; }
    WRow *t = &W.row[to]; float cx = col_x(w, c) + w->w / 2; int best = 0; for (int i = 1; i < t->n; i++) if (fabsf(col_x(t, i) + t->w / 2 - cx) < fabsf(col_x(t, best) + t->w / 2 - cx)) best = i; W.sec = t->sec; W.idx = t->first + best; }
  else if (k == K_OK) wall_open();
  else return 0;
  return 1; }
static void wall_tick(float dt) {
  if (app_now() - W.sigAt > 3) { W.sigAt = app_now(); wall_make(); } /* (an addon added or set up again elsewhere) */
  int r = row_at(W.sec, W.idx); float view = SB_H - WTOP, to = 0; if (!W.pill && r > 0) { to = W.row[r].y - 210; if (to > W.total - view + 30) to = W.total - view + 30; if (to < 0) to = 0; }
  tween_to(&W.sy, to, 0.3f, EASE_OUT); tween_tick(&W.sy, dt); timer_tick(&W.fade, dt); nudge_tick(&W.nudge, dt); covers_pump(); play_tick(dt); }
static void wall_hit(int sec, int idx) { topNav.active = 0; W.still = 0; if (sec < 0) { W.pill = 1; return; } W.pill = 0; W.sec = sec; W.idx = idx; }
static int wall_origin(float *x, float *y) { if (topNav.active) return 0; if (W.pill) { *x = mir(W.px, W.pw) + W.pw / 2; *y = WTOP + 24 - W.sy.v; return 1; } int r = row_at(W.sec, W.idx); if (r < 0) return 0;
  const WRow *w = &W.row[r]; *x = mir(col_x(w, W.idx - w->first), w->w) + w->w / 2; *y = WTOP + w->y - W.sy.v + w->h / 2; return 1; }
static void wall_draw(void) {
  int rtl = app_rtl(); float fa = W.fade.on ? 1 - powf(1 - timer_x(&W.fade), 2) : 1; gfx_opacity_push(fa); gfx_clip_push(0, WTOP - 26, SB_W, SB_H - WTOP + 26);
  gfx_offset_push(nudge_x(&W.nudge), nudge_y(&W.nudge) + WTOP - W.sy.v); float a = W.sy.v - 60, b = W.sy.v + SB_H - WTOP;
  for (int i = 0; i < W.ns; i++) if (W.ty[i] >= 0 && W.ty[i] + 60 > a && W.ty[i] < b) text_draw(T(W.s[i].title), rtl ? SB_W - X0 : X0, W.ty[i], 32, 750, WHITE_A(240), -0.3f, W.ty[i] < 1 ? VW - 420 : VW, rtl ? ALIGN_RIGHT : ALIGN_LEFT);
  W.pw = text_width(T("All catalogs"), 24, 700, 0) + 52; W.px = X0 + VW - W.pw;
  { const char *s = T("All catalogs"); int on = W.pill && !topNav.active; float w = W.pw, x = mir(W.px, w), y = -6; /* by the first section's title: Up from the first tiles */
    if (on) lglass_accent(x, y, w, 48, 24, 1); else { gfx_rrect(x, y, w, 48, 24, WHITE_A(20)); gfx_ring(x, y, w, 48, 24, 1, WHITE_A(34)); }
    text_draw(s, x + w / 2, y + 24 - text_line_height(24) / 2.0f, 24, 700, on ? ACC_FG : WHITE_A(225), 0, 0, ALIGN_CENTER); hit_add(x, y, w, 48, wall_hit, NULL, -1, 0); }
  int fr = topNav.active || W.pill ? -1 : row_at(W.sec, W.idx);
  for (int pass = 0; pass < 2; pass++) for (int i = 0; i < W.nr; i++) { const WRow *r = &W.row[i]; if (r->y + r->h + CAP_H < a || r->y > b) continue;
    if (!r->n) { if (!pass) for (int c = 0; c < 6; c++) ph_box(mir(col_x(r, c), r->w), r->y, r->w, r->h, CARD_R); continue; } /* (a collection on its way) */
    for (int c = 0; c < r->n; c++) { int k = r->first + c, foc = i == fr && k == W.idx; if (foc != pass) continue; const Fold *f = &W.s[r->sec].f[k]; const Cover *cv = cover_of(r->sec, k); float x = mir(col_x(r, c), r->w);
      unsigned long long lk = lift_key(&W, r->sec * 4096 + k); lift_begin(lk, foc, 0, x, r->y, r->w, r->h, CARD_R); tile_draw(f, cv && cv->st == 2 ? cv->art : NULL, x, r->y, r->w, r->h, r->cap); play_draw(f, r->sec * 4096 + k, x, r->y, r->w, r->h); lift_end(lk, x, r->y, r->w, r->h, CARD_R);
      hit_add(x, r->y, r->w, r->h, wall_hit, NULL, r->sec, k); } }
  if (!W.nr) text_draw(T("Nothing found."), rtl ? SB_W - X0 : X0, 70, 27, 400, WHITE_A(191), 0, 0, rtl ? ALIGN_RIGHT : ALIGN_LEFT);
  gfx_offset_pop(); gfx_clip_pop(); gfx_opacity_pop(); }
Screen foldScreen = { wall_enter, NULL, wall_key, wall_tick, wall_draw, NULL, NULL, NULL, wall_origin };

/* ---- a folder open ---- */
#define FTOP 214.0f
#define FGAP 24.0f
#define FROW 40.0f /* between a row's foot and the next title */
#define DEEP 8
typedef struct { int subs, shape, asked, had, more, paging, skipAt, skipAlt, col, dry; /* dry: pages in a row with nothing to show (all marked Not for me) */ double pageAt; ItemList items; Tween off; char title[200]; } FRow;
static struct { Fold f; Fold *sub; int nsub; FRow *row; int nrow, r, loading, flying, depth; unsigned gen; double t0; Tween sy; Timer1 fade; Nudge nudge; struct { Fold f; int r, col; } back[DEEP]; int wantR, wantCol; char bgu[512]; } F; /* bgu: the backdrop asked for the title in focus */

static void fd_clear(void) { for (int i = 0; i < F.nrow; i++) itemlist_clear(&F.row[i].items); free(F.row); F.row = NULL; F.nrow = 0; folds_free(F.sub, F.nsub); F.sub = NULL; F.nsub = 0; F.gen++; F.flying = 0; F.r = 0; tween_set(&F.sy, 0); }
static int fd_grid(void) { return F.nrow == 1 && !F.row[0].subs; }
static int fd_n(const FRow *r) { return r->subs ? F.nsub : r->items.n; }
static void fd_show(void);
static int fd_shown(const FRow *r) { return r->subs || !r->had || r->items.n; }
static void fd_size(const FRow *r, float *w, float *h) { if (r->subs) *w = r->shape == 1 ? 320 : 210; else if (fd_grid()) *w = r->shape == 1 ? (VW - 3 * FGAP) / 4 : (VW - 6 * FGAP) / 7; else *w = r->shape == 1 ? 352 : 220; *h = shape_h(r->shape, *w); }
static int fd_cols(void) { return F.row[0].shape == 1 ? 4 : 7; }
static float fd_height(const FRow *r) { float w, h; fd_size(r, &w, &h); return 52 + h + (r->subs ? CAP_H : 0) + FROW; }
static float fd_y(int i) { float y = 0; for (int k = 0; k < i; k++) if (fd_shown(&F.row[k])) y += fd_height(&F.row[k]); return y; }
static int fd_step(int i, int d) { for (i += d; i >= 0 && i < F.nrow; i += d) if (fd_shown(&F.row[i])) return i; return -1; }
static void fd_rows(void) { /* the folder's contents known: its rows, nothing in them yet */
  int s = F.nsub > 0; F.row = calloc((size_t)(F.f.n + s + 1), sizeof *F.row); if (!F.row) return; F.nrow = F.f.n + s;
  if (s) { FoldSec q = { 0 }; q.f = F.sub; q.n = F.nsub; F.row[0].subs = 1; F.row[0].shape = sec_shape(&q); }
  for (int i = 0; i < F.f.n; i++) fold_row_title(&F.f, &F.f.src[i], F.row[i + s].title, sizeof F.row[i].title);
  F.loading = 0; F.r = F.wantR < F.nrow ? F.wantR : 0; if (F.nrow) { FRow *r = &F.row[F.r]; r->col = r->subs && F.wantCol < F.nsub ? F.wantCol : 0; } timer_start(&F.fade, 0.3f); }
static void on_fmeta(cJSON *m, void *ud) { if ((unsigned)(uintptr_t)ud != F.gen || !F.loading) return; /* (its kept copy came first: the page is not made again under the focus) */
  if (m) fold_meta(m, F.f.ai, &F.f, &F.sub, &F.nsub); fd_rows(); }
static void fd_bg(void) { F.bgu[0] = 0; if (F.f.bg[0]) bg_set(F.f.bg, 0, NULL); else bg_clear(); } /* the folder's own, until its titles are there */
static int fd_follow(int now);
static void fd_show(void) { /* F.f: the folder to show */
  fd_bg(); F.t0 = app_now(); F.loading = 1;
  if (F.f.id[0]) sb_meta("collection", F.f.id, on_fmeta, (void *)(uintptr_t)F.gen); else fd_rows(); }
static void fd_enter(const void *p) {
  if (!p) { if (!fd_follow(1)) fd_bg(); timer_start(&F.fade, 0.3f); return; } /* back from a title: as it was */
  fd_clear(); while (F.depth) fold_free(&F.back[--F.depth].f); fold_free(&F.f); fold_copy(&F.f, p); F.wantR = F.wantCol = 0; fd_show(); }
int folder_open_item(const Item *it) {
  if (strcmp(it->type, "collection") || !it->id[0] || !strncmp(it->id, "coll:", 5)) return 0; /* (coll: a film's own collection, core/coll.h) */
  cJSON *a = sb_addons(); const cJSON *ad; int ai = 0; if (a) cJSON_ArrayForEach(ad, a) { if (addon_serves(ad, "meta", "collection", it->id)) break; ai++; }
  if (!a || ai >= cJSON_GetArraySize(a)) return 0;
  Fold f; memset(&f, 0, sizeof f); snprintf(f.name, sizeof f.name, "%s", it->name); snprintf(f.id, sizeof f.id, "%s", it->id); snprintf(f.bg, sizeof f.bg, "%s", it->background); f.ai = ai; f.tint = 0xff33408eu; app_go(SCR_FOLDER, &f, 0); return 1; }
static void fd_into(int i) { /* a folder in this one */
  Fold f; fold_copy(&f, &F.sub[i]); if (!f.bg[0]) snprintf(f.bg, sizeof f.bg, "%s", F.f.bg); if (F.depth == DEEP) { fold_free(&F.back[0].f); memmove(F.back, F.back + 1, (DEEP - 1) * sizeof *F.back); F.depth--; }
  F.back[F.depth].f = F.f; F.back[F.depth].r = F.r; F.back[F.depth++].col = i; memset(&F.f, 0, sizeof F.f); fd_clear(); F.f = f; F.wantR = F.wantCol = 0; fd_show(); }
static int fd_out(void) { if (!F.depth) return 0; F.depth--; fold_free(&F.f); F.f = F.back[F.depth].f; int r = F.back[F.depth].r, c = F.back[F.depth].col; fd_clear(); F.wantR = r; F.wantCol = c; fd_show(); return 1; }

static void *fd_tok(int i) { return (void *)(uintptr_t)(((uintptr_t)(F.gen & 0xfffff) << 10) | (uintptr_t)i); }
static FRow *fd_of(void *ud) { uintptr_t u = (uintptr_t)ud; int i = (int)(u & 1023); return (u >> 10) == (F.gen & 0xfffff) && i < F.nrow ? &F.row[i] : NULL; }
static void on_frow(ItemList *l, int cached, void *ud) { (void)cached; FRow *r = fd_of(ud); if (!r) { itemlist_free(l); return; }
  if (!r->had) { if (F.flying > 0) F.flying--; } else if (r->items.n && (!l->n || r->items.n > 16 || r->paging || r->col)) { itemlist_free(l); return; } /* (the fresh list after the kept one: only while nobody has moved along it) */
  itemlist_clear(&r->items); r->items = *l; free(l); int got = r->items.n; r->skipAt = got; r->skipAlt = r->items.total > got ? r->items.total : 0; r->had = 1; taste_hide_list(&r->items); r->more = got > 0;
  int k[3] = { 0 }; for (int i = 0; i < r->items.n; i++) k[r->items.items[i].shape == 1 ? 1 : r->items.items[i].shape == 2 ? 2 : 0]++; r->shape = k[1] > k[0] && k[1] >= k[2] ? 1 : k[2] > k[0] ? 2 : 0; if (r->col >= r->items.n) r->col = 0; }
static void on_fpage(ItemList *l, int more, void *ud) { FRow *r = fd_of(ud); if (!r || !r->paging) { itemlist_free(l); return; } r->paging = 0; if (!l) { r->pageAt = app_now() + 10; return; }
  int got = l->n, add = 0, cut = taste_hide_list(l); Item *g = realloc(r->items.items, (size_t)(r->items.n + l->n + 1) * sizeof *g);
  if (g) { r->items.items = g; for (int i = 0; i < l->n; i++) { int dup = !l->items[i].id[0]; for (int q = 0; q < r->items.n && !dup; q++) dup = !strcmp(g[q].id, l->items[i].id); if (!dup) g[r->items.n++] = l->items[i], add++; } }
  if (add) r->dry = 0; if (!add && !cut && got && r->skipAlt > r->skipAt) { r->skipAt = r->skipAlt; r->skipAlt = 0; r->pageAt = 0; itemlist_free(l); return; } /* (an addon that pages by its own size: from its page's end, next) */
  r->skipAlt = 0; r->skipAt += l->total > got ? l->total : got; if (!got || (!add && (!cut || ++r->dry > 5)) || more == 0 || r->items.n >= 600) r->more = 0; itemlist_free(l); }
static void fd_pump(void) { static CatalogDef d; int s = F.nsub > 0;
  for (int i = F.r > 0 ? F.r - 1 : 0, seen = 0; i < F.nrow && seen < 4 && F.flying < 3; i++) { FRow *r = &F.row[i]; if (r->subs || !fd_shown(r)) continue; seen++; if (r->asked) continue; const FoldSrc *q = &F.f.src[i - s]; r->asked = 1;
    if (!sb_disc_def_at(q->ai, q->ci, q->genre, &d)) { r->had = 1; continue; } F.flying++; sb_catalog(&d, on_frow, fd_tok(i)); }
  for (int i = s; i < F.nrow; i++) { FRow *r = &F.row[i]; if (r->subs || !r->had || r->items.n || !r->more || r->paging || app_now() < r->pageAt) continue; const FoldSrc *q = &F.f.src[i - s]; /* (a first page with nothing to show: its next ones) */
    if (!sb_disc_def_at(q->ai, q->ci, q->genre, &d) || !d.skip) r->more = 0; else { r->paging = 1; sb_catalog_page(&d, r->skipAt, on_fpage, fd_tok(i)); } break; }
  if (F.r < F.nrow) { FRow *r = &F.row[F.r]; if (!r->subs && r->had && r->more && !r->paging && r->items.n - r->col <= (fd_grid() ? 3 * fd_cols() : 8) && app_now() >= r->pageAt) { const FoldSrc *q = &F.f.src[F.r - s];
      if (!sb_disc_def_at(q->ai, q->ci, q->genre, &d) || !d.skip) r->more = 0; else { r->paging = 1; sb_catalog_page(&d, r->skipAt, on_fpage, fd_tok(F.r)); } } } }
/* another person in use: the folder open, or the wall, with their titles */
void folders_again(void) { W.up = 0; if (SCR == SCR_FOLD) wall_make(); else if (SCR == SCR_FOLDER) { fd_clear(); F.wantR = F.wantCol = 0; fd_show(); } }
/* a title marked Not for me: out of the open folder's rows */
void folders_rehide(void) { for (int i = 0; i < F.nrow; i++) { FRow *r = &F.row[i]; if (r->subs || !r->had || !taste_hide_list(&r->items)) continue; if (r->col >= r->items.n) r->col = r->items.n ? r->items.n - 1 : 0; } }
static const Item *fd_focused(void) { if (F.r >= F.nrow) return NULL; const FRow *r = &F.row[F.r]; return !r->subs && r->col < r->items.n ? &r->items.items[r->col] : NULL; }
/* The backdrop follows the highlight: asked for once it has rested (nothing is fetched while it runs along a row), shown
   0.4 s after the last move, Home's own pace. Once for each address: one that fails is not asked again every frame. A
   folder in this one wears its own picture; whatever has none, this folder's, never the title before. A row still on
   its way: the one there stays (0) */
static int fd_follow(int now) {
  if (F.loading || F.r >= F.nrow || (!now && (topNav.active || app_idle() < 0.2f))) return 0;
  const FRow *r = &F.row[F.r]; char u[512] = "", pu[512] = ""; const Item *it = fd_focused();
  if (it) { sb_bg_mid(it, u, sizeof u); sb_poster_of(it, pu, sizeof pu); } else if (r->subs && r->col < F.nsub) snprintf(u, sizeof u, "%s", F.sub[r->col].bg); else return 0;
  if (!u[0]) snprintf(u, sizeof u, "%s", F.f.bg); if (!now && !strcmp(u, F.bgu)) return 1;
  snprintf(F.bgu, sizeof F.bgu, "%s", u); int wait = now ? 0 : (int)((0.4f - app_idle()) * 1000); bg_set(u, wait > 0 ? wait : 0, pu); return 1; }
static int fd_key(int k) {
  if (k == K_BACK) return fd_out(); if (F.r >= F.nrow) { if (k == K_UP) topnav_focus(); return 1; }
  FRow *r = &F.row[F.r]; int n = fd_n(r), g = fd_grid(), c = g ? fd_cols() : 0;
  if (k == K_RIGHT) { if (r->col + 1 < n) r->col++; else nudge_start(&F.nudge, k); }
  else if (k == K_LEFT) { if (r->col > 0) r->col--; else nudge_start(&F.nudge, k); }
  else if (g && k == K_DOWN) { if (r->col + c < n) r->col += c; else if (n && r->col / c < (n - 1) / c) r->col = n - 1; else nudge_start(&F.nudge, k); }
  else if (g && k == K_UP) { if (r->col >= c) r->col -= c; else topnav_focus(); }
  else if (k == K_DOWN || k == K_UP) { int to = fd_step(F.r, k == K_UP ? -1 : 1); if (to >= 0) F.r = to; else if (k == K_UP) topnav_focus(); else nudge_start(&F.nudge, k); }
  else if (k == K_OK) { if (r->subs && r->col < F.nsub) fd_into(r->col); else { const Item *it = fd_focused(); if (it) app_open_item(it); } }
  else return 0;
  return 1; }
static void fd_tick(float dt) {
  if (F.loading && app_now() - F.t0 > 30) fd_rows(); /* (no answer at all) */
  fd_pump(); if (F.r < F.nrow && !fd_shown(&F.row[F.r])) { int to = fd_step(F.r, 1); if (to < 0) to = fd_step(F.r, -1); if (to >= 0) F.r = to; } /* its row turned out empty */
  fd_follow(0);
  float w, h, to = 0; if (F.r < F.nrow) { if (fd_grid()) { fd_size(&F.row[0], &w, &h); int l = F.row[0].col / fd_cols(); to = l > 0 ? (l - 1) * (h + FGAP) + h * 0.35f : 0; }
    else { float all = fd_y(F.nrow), view = SB_H - FTOP; to = fd_y(F.r); if (to > all - view) to = all - view; if (to < 0) to = 0; } }
  tween_to(&F.sy, to, 0.3f, EASE_OUT); tween_tick(&F.sy, dt); timer_tick(&F.fade, dt); nudge_tick(&F.nudge, dt);
  if (!fd_grid()) for (int i = 0; i < F.nrow; i++) { FRow *r = &F.row[i]; int n = fd_n(r); fd_size(r, &w, &h); float o = (r->col - 1) * (w + FGAP), most = n * (w + FGAP) - FGAP - VW; if (o > most) o = most; if (o < 0) o = 0; tween_to(&r->off, o, 0.3f, EASE_ROW); tween_tick(&r->off, dt); } }
static void fd_hit(int i, int c) { topNav.active = 0; if (i < F.nrow) { F.r = i; F.row[i].col = c; } }
static int fd_place(int i, int c, float *x, float *y, float *w, float *h) { FRow *r = &F.row[i]; fd_size(r, w, h); if (fd_grid()) { int n = fd_cols(); *x = X0 + (c % n) * (*w + FGAP); *y = (c / n) * (*h + FGAP); } else { *x = X0 + c * (*w + FGAP) - r->off.v; *y = fd_y(i) + 52; } *x = mir(*x, *w); return 1; }
static int fd_origin(float *x, float *y) { float w, h; if (topNav.active || F.r >= F.nrow || F.row[F.r].col >= fd_n(&F.row[F.r])) return 0; fd_place(F.r, F.row[F.r].col, x, y, &w, &h); *x += w / 2; *y += FTOP - F.sy.v + h / 2; return 1; }
static void fd_draw(void) {
  int rtl = app_rtl(), al = rtl ? ALIGN_RIGHT : ALIGN_LEFT, g = fd_grid(); float ex = rtl ? SB_W - X0 : X0, fa = F.fade.on ? 1 - powf(1 - timer_x(&F.fade), 2) : 1; if (F.loading) fa = 1;
  text_draw(T(F.f.name), ex, 122, 46, 800, WHITE_A(255), -0.8f, VW, al);
  gfx_clip_push(0, FTOP - 26, SB_W, SB_H - FTOP + 26); gfx_opacity_push(fa); gfx_offset_push(nudge_x(&F.nudge), nudge_y(&F.nudge) + FTOP - F.sy.v); float a = F.sy.v - 40, b = F.sy.v + SB_H - FTOP; int any = 0;
  if (F.loading) for (int c = 0; c < 8; c++) ph_box(mir(X0 + c * (220 + FGAP), 220), 52, 220, 330, CARD_R);
  for (int pass = 0; pass < 2; pass++) for (int i = 0; i < F.nrow; i++) { FRow *r = &F.row[i]; if (!fd_shown(r)) continue; any = 1; float y0 = g ? 0 : fd_y(i); if (!g && (y0 + fd_height(r) < a || y0 > b)) continue; int n = fd_n(r);
    if (!g && !pass && r->title[0]) text_draw(r->title, ex, y0, 30, 700, RGB(0xe9, 0xe9, 0xee), -0.3f, VW, al);
    if (!r->subs && !r->had) { if (!pass) for (int c = 0; c < (g ? 14 : 8); c++) { float x, y, w, h; fd_place(i, c, &x, &y, &w, &h); ph_box(x, y, w, h, CARD_R); if (!c && i == F.r && !topNav.active) gfx_ring(x, y, w, h, CARD_R, 3, WHITE_A(150)); } continue; }
    for (int c = 0; c < n; c++) { int foc = i == F.r && c == r->col && !topNav.active; if (foc != pass) continue; float x, y, w, h; fd_place(i, c, &x, &y, &w, &h); if (x > SB_W + 10 || x + w < -10 || y > b || y + h < a) continue;
      unsigned long long lk = lift_key(&F, i * 2048 + c); float hp = foc && !r->subs ? app_hold_progress() : 0; lift_begin(lk, foc, hp, x, y, w, h, CARD_R);
      if (r->subs) tile_draw(&F.sub[c], NULL, x, y, w, h, 1); else card_draw_wh(&r->items.items[c], x, y, w, h, 0, r->shape != 0, 1);
      if (hp > 0) hold_trace_draw(x, y, w, h, CARD_R, ease_apply(EASE_IN_OUT, hp)); lift_end(lk, x, y, w, h, CARD_R); hit_add(x, y, w, h, fd_hit, NULL, i, c); } }
  if (!any && !F.loading) text_draw(T("Nothing found."), ex, 20, 27, 400, WHITE_A(191), 0, 0, al);
  gfx_offset_pop(); gfx_opacity_pop(); gfx_clip_pop(); }
Screen folderScreen = { fd_enter, NULL, fd_key, fd_tick, fd_draw, fd_focused, NULL, NULL, fd_origin };
