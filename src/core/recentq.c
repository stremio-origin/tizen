#include "core/recentq.h"
#include "core/store.h"
#include "cJSON.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
int recentq_list(char out[][128], int max) { int n = 0; const cJSON *e; cJSON_ArrayForEach(e, store_node("recentSearch")) if (n < max && cJSON_IsString(e) && e->valuestring[0]) snprintf(out[n++], 128, "%s", e->valuestring); return n; }
static int part(unsigned char c) { return isalnum(c) || c >= 0x80 || c == '\''; }
void recentq_words(const char *q, const char *title, char *out, size_t cap) {
  char b[128]; while (*q == ' ') q++; snprintf(b, sizeof b, "%s", q); size_t n = strlen(b); while (n && b[n - 1] == ' ') b[--n] = 0; snprintf(out, cap, "%s", b); if (!n || !title) return;
  for (const char *p = title; *p; p++) { if ((p > title && part((unsigned char)p[-1])) || strncasecmp(p, b, n)) continue; size_t e = n; while (p[e] && part((unsigned char)p[e])) e++; if (e < cap) snprintf(out, cap, "%.*s", (int)e, p); return; } }
void recentq_add(const char *q, const char *title) {
  char w[128]; recentq_words(q, title, w, sizeof w); if (strlen(w) < 2) return; const cJSON *e; cJSON *a = cJSON_CreateArray(); cJSON_AddItemToArray(a, cJSON_CreateString(w));
  cJSON_ArrayForEach(e, store_node("recentSearch")) if (cJSON_IsString(e) && strcasecmp(e->valuestring, w) && cJSON_GetArraySize(a) < RECENTQ_MAX) cJSON_AddItemToArray(a, cJSON_CreateString(e->valuestring));
  store_set_node("recentSearch", a); }
void recentq_clear(void) { store_set_node("recentSearch", cJSON_CreateArray()); }
