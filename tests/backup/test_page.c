/* tests/backup: the phone's page for a profile's copy (src/core/httpd.c), asked for over the network as a phone does: only while
   the TV's card is open, and nothing without the code's word. The page itself is written to the file named, to look at */
#include "core/httpd.h"
#include "core/app.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
uint32_t ACC = 0xff7b5bf5u, ACC2 = 0xffa48bffu;
const char *i18n_lang(void) { return "it"; }
int i18n_rtl(void) { return 0; }
const char *T(const char *k) { return !strcmp(k, "Copy of this profile") ? "Copia di <questo> profilo" : k; }
static int fails, checks;
#define CHECK(c, what) do { checks++; if (!(c)) { fails++; printf("FAIL %s (line %d)\n", what, __LINE__); } } while (0)
static char R[65536];
static int ask(const char *path) { int s = socket(AF_INET, SOCK_STREAM, 0); struct sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons(HTTPD_PORT); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); R[0] = 0;
  if (connect(s, (struct sockaddr *)&a, sizeof a)) { close(s); return -1; } char q[3000]; int n = snprintf(q, sizeof q, "GET %s HTTP/1.1\r\nHost: tv\r\n\r\n", path); if (write(s, q, (size_t)n) != n) { close(s); return -1; }
  size_t o = 0; ssize_t k; while (o < sizeof R - 1 && (k = read(s, R + o, sizeof R - 1 - o)) > 0) o += (size_t)k; R[o] = 0; close(s); return atoi(R + 9); }
static int post(const char *path, const char *d, long say) { int s = socket(AF_INET, SOCK_STREAM, 0); struct sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons(HTTPD_PORT); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); R[0] = 0; size_t l = strlen(d), at = 0;
  if (connect(s, (struct sockaddr *)&a, sizeof a)) { close(s); return -1; } char q[400]; int n = snprintf(q, sizeof q, "POST %s HTTP/1.1\r\nHost: tv\r\nContent-Type: application/json\r\ncontent-length: %ld\r\n\r\n", path, say < 0 ? (long)l : say); if (write(s, q, (size_t)n) != n) { close(s); return -1; }
  while (at < l) { ssize_t k = send(s, d + at, l - at > 5000 ? 5000 : l - at, MSG_NOSIGNAL); if (k <= 0) break; at += (size_t)k; } shutdown(s, SHUT_WR); size_t o = 0; ssize_t k; while (o < sizeof R - 1 && (k = read(s, R + o, sizeof R - 1 - o)) > 0) o += (size_t)k; R[o] = 0; close(s); return o ? atoi(R + 9) : -1; }
static const char *body(void) { const char *b = strstr(R, "\r\n\r\n"); return b ? b + 4 : ""; }
#define K "/t/0123456789abcdef/backup"
int main(int argc, char **argv) {
  CHECK(httpd_start(), "the server"); usleep(100000);
  CHECK(ask(K "/file") == 404 && ask(K "/st") == 404 && post(K "/set", "{}", -1) == 404 && !httpd_backup_in(), "the card closed: nothing"); CHECK(ask(K) == 200 && strstr(body(), "type=\"file\"") && strstr(body(), "Copia di &lt;questo&gt; profilo") && strstr(body(), "</html>"), "its page"); if (argc > 1) { FILE *f = fopen(argv[1], "wb"); if (f) { fputs(body(), f); fclose(f); } }
  httpd_backup_offer(strdup("{\"copy\":1}"), "origin-stremio-2027-01-31.json"); int sv = httpd_backup_saved(); CHECK(ask(K "/file") == 200 && !strcmp(body(), "{\"copy\":1}") && strstr(R, "filename=\"origin-stremio-2027-01-31.json\""), "kept by the phone"); usleep(50000); CHECK(httpd_backup_saved() == sv + 1, "and known to be");
  char *big = malloc(2000001); memset(big, 'x', 2000000); big[2000000] = 0; CHECK(post(K "/set", big, -1) == 204, "a big one sent back"); char *in = httpd_backup_in(); CHECK(in && !strcmp(in, big) && !httpd_backup_in(), "whole, once"); free(in); CHECK(ask(K "/st") == 200 && !strcmp(body(), "0"), "nothing said yet"); httpd_backup_said(3); CHECK(ask(K "/st") == 200 && !strcmp(body(), "3"), "damaged");
  CHECK(post(K "/set", "abc", 50) == 400 && post(K "/set", "", 0) == 400 && post(K "/set", "abc", 99000000) == 400 && post(K "/set", "abc", -5) >= 204 && post("/t/0000000000000000/backup/set", "{}", -1) == 404 && post("/t/0123456789abcdef/note/set", "{}", -1) == 404, "cut short, empty, huge, without the code's word, elsewhere"); free(httpd_backup_in()); CHECK(!httpd_backup_in(), "none of them");
  httpd_backup_said(1); httpd_backup_offer(NULL, NULL); CHECK(ask(K "/st") == 200 && !strcmp(body(), "1") && ask(K "/file") == 404 && post(K "/set", "{}", -1) == 404, "the card closed: how it went is still told"); free(big);
  CHECK(ask("/t/0000000000000000/backup") == 404 && ask(K "/x") == 404 && ask("/t/0123456789abcdef/note") == 200 && ask("/t/0123456789abcdef") == 200, "the other pages as before");
  printf(fails ? "%d of %d checks FAILED\n" : "all ok (%d checks)\n", fails ? fails : checks, checks); return fails ? 1 : 0; }
