#include "title_request.h"
#include "core/stremio.h"
#include <pthread.h>
#include <string.h>

#define REQUEST_BYTES 2048
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static char pending[REQUEST_BYTES + 1];

/* GL thread. Copy before the managed string goes away. */
__attribute__((visibility("default"))) void sb_host_title(const char *data) {
  if (!data || !*data || strlen(data) > REQUEST_BYTES) return;
  pthread_mutex_lock(&lock);
  strcpy(pending, data);
  pthread_mutex_unlock(&lock);
}

static int segment(const char *s, size_t length, size_t capacity) {
  static const char safe[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_:.-~";
  return length && length < capacity && strspn(s, safe) == length &&
         !(length == 1 && *s == '.') && !(length == 2 && !strncmp(s, "..", 2));
}

static int valid_title(const char *uri) {
  static const char prefix[] = "stremio:///detail/";
  if (strncmp(uri, prefix, sizeof prefix - 1) || strlen(uri) >= SB_TITLE_URI_SIZE) return 0;
  const char *type = uri + sizeof prefix - 1;
  if (strncmp(type, "movie/", 6) && strncmp(type, "series/", 7)) return 0;
  const char *id = strchr(type, '/') + 1;
  const char *slash = strchr(id, '/');
  return segment(id, slash ? (size_t)(slash - id) : strlen(id), SB_ID) &&
         (!slash || segment(slash + 1, strlen(slash + 1), SB_VID));
}

/* App thread. Only accept a detail URI. Do not pass external JSON to the
   general launch parser, which also understands cast and development commands. */
void tizen_take_title(char uri[SB_TITLE_URI_SIZE]) {
  char data[sizeof pending];
  pthread_mutex_lock(&lock);
  if (!pending[0]) { pthread_mutex_unlock(&lock); return; }
  strcpy(data, pending);
  pending[0] = 0;
  pthread_mutex_unlock(&lock);

  const char *target = data;
  cJSON *root = NULL;
  if (data[0] == '{') {
    if (strstr(data, "\\u0000")) return;
    root = cJSON_ParseWithOpts(data, NULL, 1);
    const cJSON *value = cJSON_GetObjectItemCaseSensitive(root, "values");
    target = cJSON_GetStringValue(value);
  }
  if (target && valid_title(target)) strcpy(uri, target);
  cJSON_Delete(root);
}
