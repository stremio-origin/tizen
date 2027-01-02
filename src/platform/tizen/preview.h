#ifndef SB_TIZEN_PREVIEW_H
#define SB_TIZEN_PREVIEW_H
struct cJSON;
/* On the app thread, transfer an array of other public sections in display
   order. Pass NULL to remove them. Only the publisher writes the snapshot. */
void preview_set_other_sections(struct cJSON *sections);
#define TV_PREVIEW_KEY "samsungHomePreview"
typedef void (*PreviewWrite)(const char *json);
void sb_host_preview(PreviewWrite write);
void preview_tick(unsigned now_ms, int ready, int background);
#endif
