/* tests/nextready: the next episode's source chosen while this one ends (the player's own code, build/nextready/ready.h): what is
   asked and when, what plays at once, what happens when it does not open */
#include "core/stremio.h"
#include "core/seekprev.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define T(s) (s)
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
typedef struct MkvSession MkvSession;
static struct { int open, started, live, isTrailer, isP2p, closing, nextTried; double played; char type[16], id[SB_ID], vid[SB_VID], url[SB_URL_MAX], sname[700], saddon[96]; Stream st; struct { int has; char vid[SB_VID]; } next;
  struct { unsigned tok; int done, has; double bs, until; Stream best; char vid[SB_VID], info[700], url[SB_URL_MAX], addon[96], binge[96]; } nx; } P;
static unsigned nxTok; static double now, at, len; static int prevs = 1, mkvs, closed, asked; static char askedVid[SB_VID], playing[SB_URL_MAX], closeVid[SB_VID]; static StreamPartCb part; static StreamDoneCb done; static void *ud;
static double now_(void) { return now; } static double dur(void) { return len; } double video_time(void) { return at; } static int live_title(void) { return 0; } static int prev_enabled(void) { return prevs; } static int prev_available(void) { return 1; }
static int can_play(const Stream *s) { return !s->p2p; }
MkvSession *mkv_open_keys(const char *u) { (void)u; mkvs++; return (MkvSession *)&mkvs; } void mkv_close(MkvSession *m) { (void)m; mkvs--; } int mkv_key_count(MkvSession *m) { (void)m; return 0; } int mkv_dead(MkvSession *m) { (void)m; return 0; } void sp_prepare(MkvSession *m, const char *k) { (void)m; (void)k; }
unsigned sb_streams(const char *t, const char *v, StreamPartCb p, StreamDoneCb d, void *u) { (void)t; asked++; snprintf(askedVid, sizeof askedVid, "%s", v); part = p; done = d; ud = u; return 1; }
static int likeness(const Stream *s) { return (int)s->size; } /* (the closest: as the test says) */
static void set_status(const char *s) { (void)s; } static void mark_watched(void) { } static void save_progress(int p) { (void)p; } static void go_next(void); static void close_player(int a, int b) { (void)a; (void)b; closed++; P.open = 0; }
static void np_stop(void);
static void prepare(const char *v, double s, int k) { (void)s; (void)k; char t[16], id[SB_ID], vv[SB_VID]; snprintf(t, sizeof t, "%s", P.type); snprintf(id, sizeof id, "%s", P.id); snprintf(vv, sizeof vv, "%s", v); np_stop(); memset(&P, 0, sizeof P); P.open = 1; snprintf(P.type, sizeof P.type, "%s", t); snprintf(P.id, sizeof P.id, "%s", id); snprintf(P.vid, sizeof P.vid, "%s", vv); }
static void play_stream(const Stream *s, const char *v, double t) { prepare(v, t, 1); P.st = *s; P.started = 1; snprintf(P.url, sizeof P.url, "%s", s->url); snprintf(playing, sizeof playing, "%s", s->url); }
#include "ready.h"
static void go_next(void) { }
static void answer(const char *const *u, const int *like, const char *const *bg, int n, int p2p) { StreamGroup g; memset(&g, 0, sizeof g); g.n = n; g.items = calloc((size_t)n, sizeof *g.items); for (int i = 0; i < n; i++) { Stream *s = &g.items[i]; snprintf(s->url, sizeof s->url, "%s", u[i]); s->size = like[i]; s->p2p = p2p; if (bg) snprintf(s->binge, sizeof s->binge, "%s", bg[i]); snprintf(s->addon, sizeof s->addon, "A"); } StreamPartCb p = part; p(&g, 0, ud); }
static void film(const char *url) { prepare("tt1:1:1", 0, 0); snprintf(P.type, sizeof P.type, "series"); snprintf(P.id, sizeof P.id, "tt1"); P.started = P.live = 1; snprintf(P.st.url, sizeof P.st.url, "%s", url); P.next.has = 1; snprintf(P.next.vid, sizeof P.next.vid, "tt1:1:2"); len = 3000; asked = closed = 0; playing[0] = 0; NP.vid[0] = 0; }
int main(void) {
  static const char *const U[] = { "http://a/1", "http://a/2", "http://a/3" }, *const B[] = { "", "", "same" }; static const int L[] = { 10, 50, 1 };
  film("http://x"); at = 1000; np_tick(); CHECK(!asked, "not yet"); at = 2500; np_tick(); np_tick(); CHECK(asked == 1 && !strcmp(askedVid, "tt1:1:2"), "asked once, near the end"); answer(U, L, NULL, 3, 0); CHECK(!NP.done, "the others still to answer"); next_auto(); CHECK(asked == 2 && !playing[0] && !strcmp(P.vid, "tt1:1:2"), "pressed before: asked as ever"); answer(U, L, NULL, 2, 0); done(1, ud); CHECK(!strcmp(playing, "http://a/2"), "%s", playing);
  film("http://x"); at = 2500; np_tick(); answer(U, L, NULL, 3, 0); done(1, ud); CHECK(NP.done && mkvs == 1, "ready, its pictures on their way"); now += 60; next_auto(); CHECK(asked == 1 && !strcmp(playing, "http://a/2") && !strcmp(P.vid, "tt1:1:2") && !mkvs, "at once: %s", playing);
  CHECK(ready_failed() && asked == 2 && !playing[0] == 0 && P.nx.tok, "it does not open: the others asked"); playing[0] = 0; answer(U, L, NULL, 3, 0); done(1, ud); CHECK(!strcmp(playing, "http://a/1"), "not that one again: %s", playing); CHECK(!ready_failed(), "and then it is said");
  film("http://x"); at = 2500; np_tick(); answer(U, L, NULL, 1, 0); done(1, ud); next_auto(); P.played = 5; CHECK(!ready_failed(), "it played: another matter");
  film("http://x"); snprintf(P.st.binge, sizeof P.st.binge, "same"); at = 2500; np_tick(); answer(U, L, B, 3, 0); done(1, ud); next_auto(); CHECK(!strcmp(playing, "http://a/3"), "the same kind of file: %s", playing);
  film("http://x"); at = 2500; np_tick(); answer(U, L, NULL, 3, 0); done(1, ud); snprintf(P.st.url, sizeof P.st.url, "http://y"); np_tick(); CHECK(asked == 2 && !NP.rhas, "another source since: asked again"); next_auto(); CHECK(asked == 3 && !playing[0], "not ready");
  film("http://x"); at = 2500; np_tick(); answer(U, L, NULL, 3, 0); done(1, ud); now += READY_OLD + 1; next_auto(); CHECK(asked == 2 && !playing[0], "too long ago");
  film("http://x"); at = 2500; np_tick(); answer(U, L, NULL, 3, 1); done(1, ud); CHECK(!NP.rhas && !NP.has, "torrents without their engine"); next_auto(); CHECK(asked == 2, "asked"); done(0, ud); CHECK(closed == 1 && !strcmp(closeVid, "tt1:1:2"), "nothing: the title's page");
  prevs = 0; film("http://x"); at = 2500; np_tick(); answer(U, L, NULL, 3, 0); done(1, ud); CHECK(NP.rhas && !mkvs, "no seek pictures wanted: ready all the same"); film("http://x"); len = 400; at = 330; np_tick(); CHECK(asked == 1, "a short one too"); film("http://x"); P.next.has = 0; at = 2900; np_tick(); CHECK(!asked, "the last one");
  np_stop(); printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
