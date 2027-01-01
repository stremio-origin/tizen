/* The Samsung player layer (platform/tizen/video_tizen.c, as it is) over a player that behaves as the TV's:
   a jump takes 0.4 s, one after another, the position stays where it was until it is done; a pause sent during a jump is
   ignored (and said to be done); a start while it plays is refused. Usage: test_player <case> */
#include "platform/tizen/video_tizen.c"
#include <unistd.h>

void sbh_drawable(int *w, int *h) { *w = 1920; *h = 1080; }
void *sbh_native_window(void) { return (void *)1; }
void sbh_trace(const char *a, const char *b) { (void)a; (void)b; }
int sbh_newer(void) { return 1; }
int sbh_clip_open(void) { return 0; }
int hproxy_url(const char *u, const char *a, const char *b, char *out, size_t cap) { (void)u; (void)a; (void)b; (void)out; (void)cap; return 0; }
int net_pipe_sync(const char *url, const char *hd, int head, NetHdrSink hs, NetSink sink, void *ud, int stall) {
  (void)hd; (void)head; (void)stall; usleep(strstr(url, "slow") ? 700000 : 50000); char l[300];
  hs("HTTP/1.1 302 Found", ud); snprintf(l, sizeof l, "Location: %s/end", url); hs(l, ud); hs("HTTP/1.1 206 Partial Content", ud); sink((const unsigned char *)"x", 1, ud); return 206; }

/* ---- the TV's player ---- */
#define JUMP_S 0.4
static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
static struct { int state; double pos, at, readyAt; cb0 ready; void *readyU; int nj; struct { double to; cb0 cb; void *u; } j[8]; double jEnd; } F;
static int prepares, starts, refuse, busyJumps, /* (one jump at a time: another is refused) */ nTracks = 2; static char uri[4200];
static double clk(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
static void settle(void) { double n = clk(); if (F.state == PS_PLAYING && !F.nj) F.pos += n - F.at; F.at = n; }
static void *life(void *a) { (void)a; for (;;) { cb0 cb = NULL; void *u = NULL; pthread_mutex_lock(&m); settle(); double n = clk();
    if (F.ready && n >= F.readyAt) { cb = F.ready; u = F.readyU; F.ready = NULL; F.state = PS_READY; }
    else if (F.nj && n >= F.jEnd) { cb = F.j[0].cb; u = F.j[0].u; F.pos = F.j[0].to; F.nj--; memmove(F.j, F.j + 1, sizeof F.j[0] * (size_t)F.nj); F.jEnd = n + JUMP_S; }
    pthread_mutex_unlock(&m); if (cb) cb(u); usleep(4000); } return NULL; }
static int f_create(void **h) { pthread_mutex_lock(&m); memset(&F, 0, sizeof F); F.state = PS_IDLE; F.at = clk(); pthread_mutex_unlock(&m); *h = &F; return 0; }
static int f_destroy(void *h) { (void)h; pthread_mutex_lock(&m); memset(&F, 0, sizeof F); pthread_mutex_unlock(&m); return 0; }
static int f_uri(void *h, const char *u) { (void)h; snprintf(uri, sizeof uri, "%s", u); return 0; }
static int f_prepare(void *h, cb0 cb, void *u) { (void)h; prepares++; pthread_mutex_lock(&m); F.ready = cb; F.readyU = u; F.readyAt = clk() + 0.05; pthread_mutex_unlock(&m); return 0; }
static int f_start(void *h) { (void)h; int r = 0; pthread_mutex_lock(&m); settle(); starts++; if (F.state == PS_PLAYING) r = (int)0xfe6c0022; else if (refuse > 0) { refuse--; r = (int)0xfe6c0022; } else F.state = PS_PLAYING; pthread_mutex_unlock(&m); return r; }
static int f_stop(void *h) { (void)h; return 0; }
static int f_pause(void *h) { (void)h; int r = 0; pthread_mutex_lock(&m); settle(); if (F.nj) ; else if (F.state == PS_PLAYING) F.state = PS_PAUSED; else r = (int)0xfe6c0022; pthread_mutex_unlock(&m); return r; }
static int f_jump(void *h, int ms, bool exact, cb0 cb, void *u) { (void)h; (void)exact; pthread_mutex_lock(&m); settle(); int r = -1; if (F.nj < (busyJumps ? 1 : 8)) { if (!F.nj) F.jEnd = clk() + JUMP_S; F.j[F.nj].to = ms / 1000.0; F.j[F.nj].cb = cb; F.j[F.nj].u = u; F.nj++; r = 0; } pthread_mutex_unlock(&m); return r; }
static int f_pos(void *h, int *ms) { (void)h; pthread_mutex_lock(&m); settle(); *ms = (int)(F.pos * 1000); pthread_mutex_unlock(&m); return 0; }
static int f_dur(void *h, int *ms) { (void)h; *ms = 7200000; return 0; }
static int f_state(void *h, int *s) { (void)h; pthread_mutex_lock(&m); *s = F.state; pthread_mutex_unlock(&m); return 0; }
static int f_ntr(void *h, int t, int *n) { (void)h; (void)t; *n = nTracks; return 0; }
static int plays(void) { int s; f_state(NULL, &s); return s == PS_PLAYING; }

static int bad;
#define CHECK(c, ...) do { if (!(c)) { bad++; printf("FAIL "); printf(__VA_ARGS__); printf("\n"); } } while (0)
static double low = 1e9;
static void run(double s) { double end = clk() + s; while (clk() < end) { video_pump(); double t = video_time(); if (t < low) low = t; usleep(8000); } }
static void open_film(void) { video_load("http://127.0.0.1/film"); for (int i = 0; i < 40 && !video_live(); i++) run(0.1); CHECK(video_live() && video_state() == VID_PLAYING, "the film doesn't start"); }

int main(int argc, char **argv) {
  const char *c = argc > 1 ? argv[1] : ""; setbuf(stdout, NULL);
  lib = (void *)1; P.create = f_create; P.destroy = f_destroy; P.set_uri = f_uri; P.prepare_async = f_prepare; P.start = f_start; P.stop = f_stop; P.pause = f_pause; P.set_play_position = f_jump; P.get_play_position = f_pos; P.get_duration = f_dur; P.get_state = f_state; P.get_track_count = f_ntr;
  pthread_t t; pthread_create(&t, NULL, life, NULL);
  if (!strcmp(c, "pause")) { /* OK while a jump is under way: the film stops once it lands */
    open_film(); video_seek(600); run(0.1); video_pause(); run(2.5);
    CHECK(video_state() == VID_PAUSED, "not paused on the screen (%d)", video_state()); CHECK(!plays(), "paused on the screen, the TV plays on");
    CHECK(fabs(video_time() - 600) < 3, "at %.1f s, not 600", video_time());
    video_play(); run(1); CHECK(plays() && video_state() == VID_PLAYING, "it doesn't play again"); }
  else if (!strcmp(c, "again")) { /* pause during a jump, then play: the TV never paused and refuses the start */
    open_film(); video_seek(600); run(0.1); video_pause(); run(0.1); video_play(); run(2);
    CHECK(video_state() == VID_PLAYING, "state %d: %s", video_state(), video_error()); CHECK(plays(), "it doesn't play"); CHECK(video_time() > 600.5, "at %.1f s", video_time()); }
  else if (!strcmp(c, "refused")) { /* a resume refused once */
    open_film(); video_pause(); run(0.6); CHECK(!plays(), "not paused"); refuse = 1; video_play(); run(2.5);
    CHECK(video_state() == VID_PLAYING, "state %d: %s", video_state(), video_error()); CHECK(plays(), "playing on the screen, the TV stands still"); }
  else if (!strcmp(c, "stale")) { /* a second jump before the first is done */
    open_film(); video_seek(600); run(0.15); video_seek(3000); low = 1e9; run(2);
    CHECK(low > 2990, "the clock went back to %.1f s on its way to 3000", low); CHECK(fabs(video_time() - 3001) < 3, "at %.1f s", video_time()); }
  else if (!strcmp(c, "busy")) { /* a second jump refused while the first is under way: asked again */
    busyJumps = 1; open_film(); video_seek(600); run(0.1); video_seek(3000); run(2.5);
    CHECK(fabs(video_time() - 3002) < 4, "at %.1f s, not 3000", video_time()); CHECK(fabs(F.pos - video_time()) < 1, "the TV is at %.1f s", F.pos); }
  else if (!strcmp(c, "burst")) { /* a stream reopened at each jump: five quick ones open it once */
    video_load_timed("http://127.0.0.1/conv", 7200); run(1); int was = prepares; for (int i = 1; i <= 5; i++) { video_seek(i * 100); run(0.12); } run(2);
    CHECK(prepares == was + 1, "opened %d times for five quick jumps", prepares - was); CHECK(strstr(uri, "t=500"), "opened at %s", uri); CHECK(fabs(video_time() - 501) < 3 && video_state() == VID_PLAYING, "at %.1f s, state %d", video_time(), video_state()); }
  else if (!strcmp(c, "lookup")) { /* a late answer of the film before */
    video_load("http://slow.test/a"); run(0.1); video_load("http://quick.test/b"); video_seek(300); run(2);
    CHECK(!strcmp(uri, "http://quick.test/b/end"), "plays %s", uri); CHECK(prepares == 1, "%d streams opened", prepares); CHECK(fabs(video_time() - 301) < 3, "at %.1f s", video_time());
    video_load("http://slow.test/c"); run(0.1); video_unload(); run(1.2); CHECK(video_state() == VID_IDLE && prepares == 1, "a closed film started"); }
  else if (!strcmp(c, "tracks")) { nTracks = -1; open_film(); VidTrack v[8]; CHECK(video_audio_tracks(v, 8) == 0, "tracks out of nothing"); }
  else return 2;
  printf("%s: %s\n", c, bad ? "failed" : "ok"); fflush(stdout); _exit(bad != 0); }
