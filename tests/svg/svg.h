/* The drawing the app asks of the TV, written as an SVG instead: a page can be looked at, and its boxes checked, with no TV. */
#include "core/app.h"
#include "core/hit.h"
#include "core/i18n.h"
#include "core/keys.h"
#include "ui/gfx.h"
#include "ui/glass.h"
#include "ui/icon.h"
#include "ui/sound.h"
#include "ui/text.h"
#include "ui/widgets.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
uint32_t ACC = 0xff7b5bf5u, ACC2 = 0xffa48bffu, ACC_FG = 0xffffffffu; Screen *app_overlay;
static FILE *svg; static int nclip; static double nowT = 1; static int rtlOn;
static struct { float x, y, w, h; char what; } box[4000]; static int nbox; static float offY; /* what was drawn: 'a' the highlight, 't' words */
static float clx[16], cly[16], clw[16], clh[16]; static int ncl;
static void keep(char what, float x, float y, float w, float h) { if (nbox < 4000) { box[nbox].what = what; box[nbox].x = x; box[nbox].y = y + offY; box[nbox].w = w; box[nbox++].h = h; } }
static void out(const char *f, ...) { if (!svg) return; va_list a; va_start(a, f); vfprintf(svg, f, a); va_end(a); }
static const char *col(uint32_t c) { static char b[4][64]; static int k; k = (k + 1) & 3; snprintf(b[k], 64, "rgb(%u,%u,%u)\" fill-opacity=\"%.3f", (c >> 16) & 255, (c >> 8) & 255, c & 255, (c >> 24) / 255.0); return b[k]; }
static const char *stk(uint32_t c) { static char b[64]; snprintf(b, 64, "rgb(%u,%u,%u)\" stroke-opacity=\"%.3f", (c >> 16) & 255, (c >> 8) & 255, c & 255, (c >> 24) / 255.0); return b; }
static void svg_open(const char *p) { nbox = 0; ncl = 0; offY = 0; svg = p ? fopen(p, "w") : NULL; out("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 1920 1080\" font-family=\"Segoe UI,Arial,sans-serif\"><rect width=\"1920\" height=\"1080\" fill=\"#241d38\"/>\n"); }
static void svg_close(void) { out("</svg>\n"); if (svg) fclose(svg); svg = NULL; }
void gfx_rect(float x, float y, float w, float h, uint32_t c) { out("<rect x=\"%.1f\" y=\"%.1f\" width=\"%.1f\" height=\"%.1f\" fill=\"%s\"/>\n", x, y, w, h, col(c)); }
void gfx_rrect(float x, float y, float w, float h, float r, uint32_t c) { out("<rect x=\"%.1f\" y=\"%.1f\" width=\"%.1f\" height=\"%.1f\" rx=\"%.1f\" fill=\"%s\"/>\n", x, y, w, h, r, col(c)); }
void gfx_ring(float x, float y, float w, float h, float r, float t, uint32_t c) { out("<rect x=\"%.1f\" y=\"%.1f\" width=\"%.1f\" height=\"%.1f\" rx=\"%.1f\" fill=\"none\" stroke-width=\"%.1f\" stroke=\"%s\"/>\n", x + t / 2, y + t / 2, w - t, h - t, r - t / 2, t, stk(c)); }
void gfx_circle(float x, float y, float r, uint32_t c) { out("<circle cx=\"%.1f\" cy=\"%.1f\" r=\"%.1f\" fill=\"%s\"/>\n", x, y, r, col(c)); }
void gfx_clip_push(float x, float y, float w, float h) { clx[ncl & 15] = x; cly[ncl & 15] = y + offY; clw[ncl & 15] = w; clh[ncl++ & 15] = h; out("<clipPath id=\"c%d\"><rect x=\"%.1f\" y=\"%.1f\" width=\"%.1f\" height=\"%.1f\"/></clipPath><g clip-path=\"url(#c%d)\">\n", nclip, x, y, w, h, nclip); nclip++; }
void gfx_clip_pop(void) { ncl--; out("</g>\n"); }
void gfx_opacity_push(float k) { out("<g opacity=\"%.3f\">\n", k); }
void gfx_opacity_pop(void) { out("</g>\n"); }
static float offs[8]; static int noff;
void gfx_offset_push(float dx, float dy) { offs[noff++] = dy; offY += dy; out("<g transform=\"translate(%.1f %.1f)\">\n", dx, dy); }
void gfx_offset_pop(void) { offY -= offs[--noff]; out("</g>\n"); }
void lglass_accent(float x, float y, float w, float h, float r, float a) { keep('a', x, y, w, h); gfx_rrect(x, y, w, h, r, col_alpha(ACC, a)); }
static float cw_of(const char *s, int px, int wt) { float n = 0; for (; *s; s++) if (((unsigned char)*s & 0xc0) != 0x80) n += strchr("iljt.,:;'| ", *s) ? 0.30f : *s >= 'A' && *s <= 'Z' ? 0.68f : 0.55f; return n * px * (wt >= 700 ? 1.04f : 1); }
float text_width(const char *s, int px, int wt, float tr) { (void)tr; return cw_of(s, px, wt); }
int text_line_height(int px) { return (int)(px * 1.36f); }
float text_draw(const char *s, float x, float y, int px, int wt, uint32_t c, float tr, float maxW, int align) { (void)tr; float w = cw_of(s, px, wt); char b[256]; size_t n = 0; int cut = maxW > 0 && w > maxW; if (cut) w = maxW; float at = 0;
  for (const char *p = s; *p && n < sizeof b - 12; p++) { char o[2] = { *p, 0 }; at += ((unsigned char)*p & 0xc0) == 0x80 ? 0 : cw_of(o, px, wt); if (cut && at > maxW - px * 0.8f) { if (((unsigned char)*p & 0xc0) == 0x80) continue; memcpy(b + n, "\xe2\x80\xa6", 3); n += 3; break; } if (*p == '&') { memcpy(b + n, "&amp;", 5); n += 5; } else if (*p == '<') { memcpy(b + n, "&lt;", 4); n += 4; } else b[n++] = *p; } b[n] = 0;
  float l = align == ALIGN_RIGHT ? x - w : align == ALIGN_CENTER ? x - w / 2 : x; keep('t', l, y, w, (float)text_line_height(px));
  out("<text x=\"%.1f\" y=\"%.1f\" font-size=\"%d\" font-weight=\"%d\" text-anchor=\"%s\" fill=\"%s\">%s</text>\n", x, y + px * 1.05f, px, wt, align == ALIGN_RIGHT ? "end" : align == ALIGN_CENTER ? "middle" : "start", col(c), b); return w; }
void icon_draw(const char *name, float x, float y, float s, uint32_t c) { (void)name; out("<path d=\"M%.1f %.1fl%.1f %.1fl%.1f %.1f\" fill=\"none\" stroke-width=\"3\" stroke=\"%s\"/>\n", x + s * .15f, y + s * .55f, s * .25f, s * .25f, s * .45f, -s * .55f, stk(c)); }
float key_hint(float x, float y, int key, const char *label, uint32_t c, int right) { const char *k = key == K_OK ? "OK" : key == K_BACK ? "\xe2\x86\xa9" : key == KH_CH ? "CH" : "\xe2\x97\x86"; float w = 44 + text_width(label, 22, 500, 0), l = right ? x - w : x; gfx_circle(right ? x - 17 : x + 17, y, 17, WHITE_A(40)); text_draw(k, right ? x - 17 : x + 17, y - 10, 15, 700, WHITE_A(230), 0, 0, ALIGN_CENTER); text_draw(label, right ? l : l + 44, y - 15, 22, 500, c, 0, 0, ALIGN_LEFT); return w; }
static struct { float x, y, w, h; HitFn f; int a, b; } hits[400]; static int nhit;
void hit_add(float x, float y, float w, float h, HitFn f, HitFn act, int a, int b) { (void)act; if (nhit < 400) { hits[nhit].x = x; hits[nhit].y = y + offY; hits[nhit].w = w; hits[nhit].h = h; hits[nhit].f = f; hits[nhit].a = a; hits[nhit++].b = b; } }
void hit_shield(float x, float y, float w, float h) { (void)x; (void)y; (void)w; (void)h; nhit = 0; }
void sound_focus(void) {} void sound_play(int w) { (void)w; }
double app_now(void) { return nowT; } float app_dt(void) { return 1 / 60.0f; } int app_rtl(void) { return rtlOn; }
static int nudged; void nudge_start(Nudge *n, int k) { (void)n; (void)k; nudged++; } void nudge_tick(Nudge *n, float dt) { (void)n; (void)dt; } float nudge_x(const Nudge *n) { (void)n; return 0; } float nudge_y(const Nudge *n) { (void)n; return 0; }
/* pictures: one address stands for the texture; GL's own names are never asked for */
static const char *picHref = "picture.jpg";
void gfx_image(GLuint t, float x, float y, float w, float h, float r, uint32_t c, float u0, float v0, float u1, float v1) { (void)t; (void)c; (void)u0; (void)v0; (void)u1; (void)v1; keep('i', x, y, w, h); out("<clipPath id=\"c%d\"><rect x=\"%.1f\" y=\"%.1f\" width=\"%.1f\" height=\"%.1f\" rx=\"%.1f\"/></clipPath><image clip-path=\"url(#c%d)\" href=\"%s\" x=\"%.1f\" y=\"%.1f\" width=\"%.1f\" height=\"%.1f\" preserveAspectRatio=\"none\"/>\n", nclip, x, y, w, h, r, nclip, picHref, x, y, w, h); nclip++; }
void gfx_ring_out(float x, float y, float w, float h, float r, float t, uint32_t c) { gfx_ring(x - t, y - t, w + 2 * t, h + 2 * t, r + t, t, c); }
void gfx_scale_push(float sx, float sy, float ox, float oy) { out("<g transform=\"translate(%.2f %.2f) scale(%.4f %.4f)\">\n", ox * (1 - sx), oy * (1 - sy), sx, sy); }
void gfx_scale_pop(void) { out("</g>\n"); }
int gfx_live_shapes(int on) { return on; }
