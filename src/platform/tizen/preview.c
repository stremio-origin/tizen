#include "preview.h"
#include "core/stremio.h"
#include "core/store.h"
#include "core/profiles.h"
#include "title_request.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define PACKAGE_ID "StrOrigTV1"
#define MAX_TILES 3
#define CHECK_MS 15000u
#define REFRESH_MS 600000u
#define SECONDS_PER_MINUTE 60
#define PREVIEW_USED "samsungPreviewUsed"

/* Registered by the host before the app thread starts. Only that thread reads the library. */
static PreviewWrite publish;
__attribute__((visibility("default"))) void sb_host_preview(PreviewWrite write) { publish = write; }

static int digits(const char *s, size_t n) {
  return n && n <= 10 && strspn(s, "0123456789") == n;
}

/* Do not export addon URLs, custom identifiers, stream data or account parameters. */
static int public_id(const Item *it) {
  size_t n = strlen(it->id);
  if (strncmp(it->id, "tt", 2) || !digits(it->id + 2, n - 2)) return 0;
  if (!strcmp(it->type, "movie")) return !*it->videoId || !strcmp(it->videoId, it->id);
  if (strcmp(it->type, "series") || strncmp(it->videoId, it->id, n) || it->videoId[n] != ':') return 0;
  const char *season = it->videoId + n + 1, *sep = strchr(season, ':');
  return sep && digits(season, (size_t)(sep-season)) && digits(sep+1, strlen(sep+1));
}

static cJSON *tile_for(const Item *it, int position) {
  if (!it->cw || !*it->name || !public_id(it) || !(it->progress >= 0 && it->progress < 1)) return NULL;
  char art[256], uri[SB_TITLE_URI_SIZE];
  snprintf(art, sizeof art, "https://images.metahub.space/background/medium/%s/img", it->id);
  snprintf(uri, sizeof uri, "stremio:///detail/%s/%s%s%s", it->type, it->id, *it->videoId ? "/" : "", it->videoId);
  cJSON *tile = cJSON_CreateObject();
  if (!tile) return NULL;
  cJSON_AddStringToObject(tile, "title", it->name);
  cJSON_AddStringToObject(tile, "image_url", art);
  cJSON_AddStringToObject(tile, "image_ratio", "16by9");
  cJSON_AddStringToObject(tile, "action_data", uri);
  cJSON_AddNumberToObject(tile, "position", position);
  cJSON_AddBoolToObject(tile, "is_playable", 1);
  cJSON_AddBoolToObject(tile, "is_resumable", it->progress > 0);
  cJSON_AddBoolToObject(tile, "is_progress", it->progress > 0);
  cJSON_AddNumberToObject(tile, "progress", round(it->progress * 100));
  /* Trakt sometimes supplies a fraction without a length. Do not invent a runtime. */
  if (it->left > 0 && isfinite(it->left)) {
    double duration = (double)it->left * SECONDS_PER_MINUTE / (1.0 - it->progress);
    cJSON_AddNumberToObject(tile, "duration", round(duration));
    cJSON_AddNumberToObject(tile, "playback", round(duration * it->progress));
  }
  return tile;
}

/* Samsung takes a complete package snapshot. Keep a single writer and build
   from Origin's own source data. The TV's read format differs from its input. */
static cJSON *other_sections;
static int sections_changed;

void preview_set_other_sections(cJSON *sections) {
  if (sections && !cJSON_IsArray(sections)) {
    cJSON_Delete(sections);
    return;
  }
  cJSON_Delete(other_sections);
  other_sections = sections;
  sections_changed = 1;
}

static char *snapshot(const ItemList *list) {
  cJSON *root = cJSON_CreateObject();
  if (!root) return NULL;
  cJSON *sections = other_sections ? cJSON_Duplicate(other_sections, 1) : cJSON_CreateArray();
  if (!cJSON_IsArray(sections) || !cJSON_AddItemToObject(root, "sections", sections)) {
    cJSON_Delete(sections);
    cJSON_Delete(root);
    return NULL;
  }
  if (!cJSON_AddStringToObject(root, "package_name", PACKAGE_ID)) {
    cJSON_Delete(root);
    return NULL;
  }
  cJSON *tiles = NULL;
  int count = 0;
  for (int i = 0; i < list->n && count < MAX_TILES; i++) {
    cJSON *tile = tile_for(&list->items[i], count + 1);
    if (!tile) continue;
    if (!tiles) {
      cJSON *section = cJSON_CreateObject();
      cJSON_AddItemToArray(sections, section);
      cJSON_AddStringToObject(section, "title", "Continue Watching");
      cJSON_AddNumberToObject(section, "position", cJSON_GetArraySize(sections));
      tiles = cJSON_AddArrayToObject(section, "tiles");
    }
    cJSON_AddItemToArray(tiles, tile);
    count++;
  }
  char *json = cJSON_PrintUnformatted(root);
  cJSON_Delete(root);
  return json;
}

static int allowed(void) {
  if (strcmp(store_get(TV_PREVIEW_KEY, "false"), "true") || !sb_signed_in() ||
      !profiles_on() || !profiles_is_main() || profiles_count() != 1) return 0;
  const Profile *p = profiles_get(PROF_MAIN);
  return p && !p->kids && !p->del && !*p->pin;
}

void preview_tick(unsigned now_ms, int ready, int background) {
  static unsigned serial, checked, written;
  static int initialized, enabled, behind;
  static char *last;
  if (!publish) return;
  int leaving = background && !behind;
  behind = background;
  unsigned current = store_serial();
  int recent = !sections_changed && initialized && !leaving && now_ms - checked < CHECK_MS;
  if (recent && current == serial) return;
  serial = current;
  int share = allowed();
  if (share && !ready) return;
  if (recent && enabled == share) return;
  int changed = sections_changed || !initialized || enabled != share;
  enabled = share;
  initialized = 1;
  checked = now_ms;
  if (!sections_changed && !share && !strcmp(store_get(PREVIEW_USED, "false"), "false")) return;
  if (!changed && (!share || (!leaving && now_ms - written < REFRESH_MS))) return;
  ItemList list = {0};
  if (share) {
    if (strcmp(store_get(PREVIEW_USED, "false"), "true")) store_set(PREVIEW_USED, "true");
    lib_cw_items(&list);
  }
  char *json = snapshot(&list);
  itemlist_clear(&list);
  if (!json) return;
  sections_changed = 0;
  if (!last || strcmp(last, json)) {
    publish(json);
    written = now_ms;
    cJSON_free(last);
    last = json;
  } else cJSON_free(json);
}
