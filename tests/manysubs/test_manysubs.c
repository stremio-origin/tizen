/* A film with 40 subtitle tracks: every one is in the player's list, and every one shows every line of its own.
   The reader is the app's (core/mkvsubs.c); the list is made by the player's own load_emb_tracks, copied out of
   screens/player.c by run.sh (player_part.h). Usage: test_manysubs <film.mkv> <tracks.txt> */
#include "core/mkvsubs.h"
#include "core/video.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

/* ---- the network: ranges of a file on the disk ---- */
static const char *film;
struct NetRange { int x; };
NetRange *net_range_new(void) { return calloc(1, sizeof(NetRange)); }
void net_range_free(NetRange *r) { free(r); }
void net_range_stoppable(NetRange *r, int (*stop)(void *), void *ud) { (void)r; (void)stop; (void)ud; }
int net_range_get(NetRange *r, const char *url, long long start, long len, unsigned char **out, long *got, long long *total, int *st, int ms) {
  (void)r; (void)url; (void)ms; FILE *f = fopen(film, "rb"); if (!f) return NR_NET; fseek(f, 0, SEEK_END); long long size = ftell(f);
  if (total) *total = size; if (st) *st = 206; if (start >= size) { fclose(f); if (st) *st = 416; return NR_HTTP; }
  *out = malloc((size_t)len + 1); fseek(f, (long)start, SEEK_SET); *got = (long)fread(*out, 1, (size_t)len, f); (*out)[*got] = 0; fclose(f); return NR_OK; }

/* ---- the player around load_emb_tracks ---- */
static MkvSession *mkv;
static int video_live_(void) { return 0; }
static int video_text_tracks_(VidTrack *o, int max) { (void)o; (void)max; return 0; } /* (as on Samsung) */
#define video_live video_live_
#define video_text_tracks video_text_tracks_
static void pics_preload(int l) { (void)l; }
static void auto_sub(void) { }
static void refresh_tray(int k) { (void)k; }
#include "player_part.h"

static int bad;
#define CHECK(c, ...) do { if (!(c)) { bad++; printf("FAIL "); printf(__VA_ARGS__); printf("\n"); } } while (0)
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }

static char want[256][16];
static int speaks(int k, int c) { return c % 3 != 2 || !k || !strcmp(want[k], "ita"); } /* (as make.py writes them) */

int main(int argc, char **argv) {
  if (argc < 3) return 2; film = argv[1];
  int nw = 0; FILE *f = fopen(argv[2], "r"); if (!f) return 2; while (nw < 256 && fscanf(f, "%15s", want[nw]) == 1) nw++; fclose(f);
  mkv = mkv_open("http://film/", 0, 0); double t0 = now();
  while (mkv_state(mkv) == MKV_STARTING && now() - t0 < 20) usleep(20000);
  CHECK(mkv_state(mkv) == MKV_HARVESTING, "the file isn't read: %s", mkv_error(mkv));
  load_emb_tracks();
  CHECK(P.nEmb == nw, "%d subtitles in the player's list, %d in the file", P.nEmb, nw);
  int ita = 0; for (int i = 0; i < P.nEmb; i++) if (!strncmp(P.emb[i].lang, "it", 2)) ita = 1;
  CHECK(ita, "no Italian in the list");
  /* each track's lines, one moment after the other */
  int missing[256] = { 0 }, total = 0;
  for (int c = 0; c < 12; c++) { double t = 3 + c * 4; mkv_set_pos(mkv, t, 60); double at = now(); int left = nw;
    while (left && now() - at < 3) { left = 0;
      for (int k = 0; k < nw; k++) { MkvLine l[4]; char tb[512]; if (speaks(k, c) && !mkv_lines_at(mkv, k, t, l, 4, tb, sizeof tb)) left++; }
      if (left) usleep(50000); }
    for (int k = 0; k < nw; k++) { MkvLine l[4]; char tb[512], w[64]; if (!speaks(k, c)) continue; int n = mkv_lines_at(mkv, k, t, l, 4, tb, sizeof tb); snprintf(w, sizeof w, "%s %d line %d", want[k], k, c);
      if (!n || strcmp(l[0].t, w)) { missing[k]++; total++; } } }
  for (int k = 0; k < nw; k++) if (missing[k]) printf("  track %d (%s): %d lines missing\n", k + 1, want[k], missing[k]);
  CHECK(!total, "%d lines missing", total);
  mkv_close(mkv); printf(bad ? "%d failed\n" : "all ok\n", bad); return bad != 0;
}
