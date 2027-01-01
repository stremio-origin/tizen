/* typing from the phone (ui/phonetype.c), with the phone played by the test */
#include "core/httpd.h"
static char phoneSays[200]; static int phoneSeq, phonePlain;
int httpd_url(const char *s, char *o, size_t cap) { (void)s; snprintf(o, cap, "http://tv.local:8123/q"); return 1; }
int httpd_typed(int since, char *o, size_t cap) { if (phoneSeq > since) snprintf(o, cap, "%s", phoneSays); return phoneSeq; }
void httpd_plain(void) { phonePlain++; }
int qr_draw(const char *t, float x, float y, float s, float r, float p) { (void)t; (void)p; keep('i', x, y, s, s); gfx_rrect(x, y, s, s, r, 0xffffffffu); return 1; }
#include "ui/phonetype.c"
static void phone_types(const char *s) { snprintf(phoneSays, sizeof phoneSays, "%s", s); phoneSeq++; }
