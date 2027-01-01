/* tests/folders: the services' logos (assets/icons.plats.json) as the app's own rasteriser draws them (src/ui/icon.c): each as
   wide and as high as src/ui/platlogo.c takes it to be, in the middle of its square, neither empty nor a solid block */
#include "ui/icon.c"
#include "ui/platlogo.c"
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
static void look(const char *name, float want) {
  int def = -1; for (int i = 0; i < ndefs; i++) if (!strcmp(defs[i].name, name)) def = i;
  CHECK(def >= 0, "no %s", name); if (def < 0) return;
  enum { N = 400 }; Shape sh = { 0 }; parse_path(defs[def].d, &sh); unsigned char *b = rasterise(&sh, defs[def].vb, N); int x0 = N, x1 = -1, y0 = N, y1 = -1; long on = 0;
  for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) if (b[y * N + x] > 127) { on++; if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
  float w = x1 - x0 + 1, h = y1 - y0 + 1, r = w / h, full = on / (w * h);
  CHECK(fabsf(r / want - 1) < 0.05f, "%s: %.3f wide over high, taken for %.3f", name, r, want);
  CHECK(abs(x0 + x1 + 1 - N) <= 8 && abs(y0 + y1 + 1 - N) <= 8, "%s: off its middle (%d-%d, %d-%d)", name, x0, x1, y0, y1);
  CHECK(fmaxf(w, h) > N * 0.97f, "%s: small in its square", name); CHECK(full > 0.12f && full < 0.85f, "%s: %.0f%% covered", name, full * 100);
  printf("%-10s %.3f  %2.0f%%\n", name, r, full * 100); free(b); for (int i = 0; i < sh.n; i++) free(sh.polys[i].p); free(sh.polys); }
int main(int argc, char **argv) {
  CHECK(argc > 1 && icon_init(argv[1]), "the icons"); CHECK(icon_exists("pl_corner"), "the cut");
  for (int i = 0; i < NLOGO; i++) { if (LOGO[i].mark) look(LOGO[i].mark, LOGO[i].mr); if (LOGO[i].word) look(LOGO[i].word, LOGO[i].wr); }
  for (int i = 0; i < ndefs; i++) free(defs[i].d); printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
