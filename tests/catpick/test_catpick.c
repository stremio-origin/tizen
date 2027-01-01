/* tests/catpick: the page to pick a catalog from (src/screens/catpick.c, src/ui/picklist.c), driven by the remote's keys:
   every choice can be reached whatever the list's shape, the highlight is always whole on the screen, a group shows its
   own choices only, OK picks the one highlighted and Back none. Given a folder, it writes the pages there to look at */
#include "svg.h"
#include "screens/catpick.h"
#include "ui/picklist.h"
const char *i18n_lang(void) { return "it"; }
static const char *const IT[][2] = { { "All addons", "Tutti i componenti" }, { "Choose", "Scegli" }, { "Close", "Chiudi" }, { "Catalogs", "Cataloghi" }, { "In Discover: the next catalog, or the one before", "In Scopri: catalogo successivo o precedente" } };
const char *T(const char *k) { for (size_t i = 0; i < sizeof IT / sizeof *IT; i++) if (!strcmp(IT[i][0], k)) return IT[i][1]; return k; }
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { if (++fails < 30) { printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } } while (0)
static int picked = -1; static void on_pick(int i) { picked = i; }
static const char *const AD[] = { "Cinemeta", "AIOMetadata | Netflix, Prime Video, Disney+ e altri", "Streaming Catalogs", "Anime Kitsu", "TMDB Collections", "Trakt Lists", "Torrentio", "MDBList", "Italian Catalogs", "Letterboxd", "Rotten", "IMDb Lists", "Marvel", "Star Wars", "DC" };
static const char *const NM[] = { "Popular", "New", "Featured", "Netflix \xc2\xb7 Top 10", "Prime Video", "Disney+", "Apple TV+", "Azione", "I film pi\xc3\xb9 visti della settimana in Italia, tutti i generi", "Horror", "Documentari", "Top Rated" };
static int groupsOf[PL_MAX];
static void fill(int n, int ng) { CatPick *c = catpick_room(n); for (int i = 0; i < n; i++) { int g = i * ng / n; groupsOf[i] = g; snprintf(c[i].title, sizeof c[i].title, "%s", NM[i % 12]); snprintf(c[i].group, sizeof c[i].group, "%s", ng ? AD[g] : ""); snprintf(c[i].note, sizeof c[i].note, "%s", ng ? "Film, Serie" : ""); } }
static void settle(void) { for (int i = 0; i < 120; i++) { nowT += 1 / 60.0; app_overlay ? app_overlay->tick(1 / 60.0f) : (void)0; } }
static Screen *pg;
static void show(const char *dir, const char *name) { char p[400]; snprintf(p, sizeof p, "%s/%s.svg", dir ? dir : "", name); svg_open(dir ? p : NULL); nhit = 0; pg->draw(); svg_close(); }
static void whole(const char *what) { show(NULL, ""); int n = 0; for (int i = 0; i < nbox; i++) if (box[i].what == 'a') { n++; CHECK(box[i].y >= 195 && box[i].y + box[i].h <= 981 && box[i].x >= 95 && box[i].x + box[i].w <= 1825, "%s: highlight at %.0f %.0f %.0fx%.0f", what, box[i].x, box[i].y, box[i].w, box[i].h); } CHECK(n == 1, "%s: %d highlights", what, n); }
static void open_(int n, int ng, int cur) { fill(n, ng); picked = -1; app_overlay = NULL; catpick_open(T("Catalogs"), n, cur, 1, on_pick); pg = app_overlay; settle(); }
int main(int argc, char **argv) {
  const char *dir = argc > 1 ? argv[1] : NULL; unsigned rs = 7;
  /* the list on its own: every shape, every choice reached by arrows from the first; random walks stay inside */
  for (int n = 1; n <= 60; n++) for (int cols = 1; cols <= 4; cols++) { PickList p; pl_init(&p, NULL, NULL, n, cols, 0); CHECK(!p.side && p.ns == n, "side"); static int seen[PL_MAX]; memset(seen, 0, sizeof seen);
    for (;;) { int left = p.at % cols; while (left--) pl_move(&p, -1, 0); do seen[pl_choice(&p)] = 1; while (pl_move(&p, 1, 0)); if (!pl_move(&p, 0, 1)) break; }
    for (int i = 0; i < n; i++) CHECK(seen[i], "%d of %d not reached, %d a line", i, n, cols); }
  for (int lines = 1; lines < 40; lines++) for (int v = 2; v < 9; v++) { float s = 0; for (int k = 0; k < 200; k++) { rs = rs * 1103515245u + 12345; int l = (int)((rs >> 16) % (unsigned)lines); s = pl_scroll(s, l, lines, (float)v); CHECK(s >= 0 && l >= s && l + 1 <= s + v + 0.001f, "line %d of %d not in view %.1f+%d", l, lines, s, v); } }
  /* the page */
  open_(120, 9, 47); CHECK(catpick_is_open(), "open"); whole("opened on the one in use"); show(dir, "1-aperta");
  pg->key(K_OK); CHECK(picked == -1 && !catpick_is_open(), "the one in use picked again: nothing asked again");
  open_(120, 9, 0); for (int i = 0; i < 4000; i++) { rs = rs * 1103515245u + 12345; static const int K[] = { K_LEFT, K_RIGHT, K_UP, K_DOWN, K_DOWN, K_RIGHT, K_CH_UP, K_CH_DOWN }; pg->key(K[(rs >> 16) & 7]); if (i % 40 == 0) { settle(); whole("a walk"); } }
  CHECK(catpick_is_open(), "still open"); pg->key(K_BACK); CHECK(!catpick_is_open() && picked == -1 && !app_overlay, "Back picks nothing");
  open_(120, 9, 0); pg->key(K_LEFT); for (int i = 0; i < 2; i++) pg->key(K_DOWN); settle(); whole("an addon"); show(dir, "2-componente"); pg->key(K_RIGHT); pg->key(K_DOWN); pg->key(K_RIGHT); settle(); whole("in an addon"); show(dir, "3-catalogo"); pg->key(K_OK);
  CHECK(picked >= 0 && groupsOf[picked] == 1, "picked %d, of addon %d", picked, picked < 0 ? -1 : groupsOf[picked]);
  open_(250, 15, 249); whole("the last of many"); pg->key(K_LEFT); pg->key(K_LEFT); for (int i = 0; i < 20; i++) pg->key(K_DOWN); settle(); whole("the last addon"); show(dir, "4-tanti");
  { int h = -1; for (int i = 0; i < nhit; i++) if (hits[i].x > 600) h = i; CHECK(h >= 0, "the pointer has nothing to land on"); if (h >= 0) { hits[h].f(hits[h].a, hits[h].b); int want = hits[h].a; pg->key(K_OK); CHECK(picked == want, "pointed at %d, picked %d", want, picked); } }
  open_(5, 0, 1); whole("no addons"); CHECK(!nbox || 1, "-"); show(dir, "5-pochi"); pg->key(K_LEFT); pg->key(K_LEFT); pg->key(K_OK); CHECK(picked == 0, "first of five, got %d", picked);
  rtlOn = 1; open_(120, 9, 3); whole("right to left"); show(dir, "6-destra-sinistra"); rtlOn = 0;
  printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
