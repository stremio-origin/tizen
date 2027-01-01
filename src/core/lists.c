#include "core/lists.h"
#include "core/json.h"
#include "core/store.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
static const cJSON *at(int i) { return i == LISTS_ALL ? store_root_node("listAll") : i < 0 ? NULL : cJSON_GetArrayItem(store_node("myLists"), i); }
int lists_n(void) { const cJSON *a = store_node("myLists"); int n = cJSON_IsArray(a) ? cJSON_GetArraySize(a) : 0; return n > LISTS_MAX ? LISTS_MAX : n; }
const char *lists_id(int i) { return i == LISTS_ALL ? "all" : js_str(at(i), "id", ""); }
const char *lists_name(int i) { return js_str(at(i), "name", ""); }
int lists_count(int i) { return cJSON_GetArraySize(js_arr(at(i), "items")); }
static cJSON *find(const cJSON *l, const char *id) { cJSON *e; cJSON_ArrayForEach(e, js_arr(l, "items")) if (!strcmp(js_str(e, "id", ""), id)) return e; return NULL; }
int lists_has(int i, const char *id) { return find(at(i), id) != NULL; }
static cJSON *copy(void) { const cJSON *a = store_node("myLists"); return cJSON_IsArray(a) ? cJSON_Duplicate(a, 1) : cJSON_CreateArray(); }
int lists_new(const char *name) {
  char nm[64]; while (*name == ' ') name++; snprintf(nm, sizeof nm, "%.40s", name); size_t l = strlen(nm); while (l && (nm[l - 1] == ' ' || ((unsigned char)nm[l - 1] >= 0xc0))) nm[--l] = 0; if (!l) return -1; /* (never half a letter at the cut) */
  int n = lists_n(), top = 0; for (int i = 0; i < n; i++) { if (!strcasecmp(lists_name(i), nm)) return i; int v = atoi(lists_id(i)); if (v > top) top = v; } if (n >= LISTS_MAX) return -1;
  int seq = (int)js_num(store_node("myListsSeq"), "n", 0); if (seq > top) top = seq; cJSON *q = cJSON_CreateObject(); cJSON_AddNumberToObject(q, "n", top + 1); store_set_node("myListsSeq", q); /* (a number never used again: a new list takes nothing of a deleted one's place on Home) */
  char id[16]; snprintf(id, sizeof id, "%d", top + 1); cJSON *a = copy(), *o = cJSON_CreateObject(); cJSON_AddStringToObject(o, "id", id); cJSON_AddStringToObject(o, "name", nm); cJSON_AddArrayToObject(o, "items"); cJSON_AddItemToArray(a, o); store_set_node("myLists", a); return n; }
void lists_toggle(int i, const Item *it) {
  int all = i == LISTS_ALL; if ((!all && (i < 0 || i >= lists_n())) || !it->id[0]) return; cJSON *a = all ? at(i) ? cJSON_Duplicate(at(i), 1) : cJSON_CreateObject() : copy(), *l = all ? a : cJSON_GetArrayItem(a, i); if (all && !js_arr(l, "items")) { cJSON_DeleteItemFromObjectCaseSensitive(l, "items"); cJSON_AddArrayToObject(l, "items"); } cJSON *e = find(l, it->id), *its = cJSON_GetObjectItemCaseSensitive(l, "items");
  if (e) cJSON_Delete(cJSON_DetachItemViaPointer(its, e));
  else { cJSON *o = cJSON_CreateObject(); const struct { const char *k, *v; } F[] = { { "id", it->id }, { "type", it->type }, { "name", it->name }, { "poster", it->poster }, { "bg", it->background }, { "logo", it->logo }, { "meta", it->metaLine } };
    for (size_t k = 0; k < sizeof F / sizeof *F; k++) if (F[k].v[0]) cJSON_AddStringToObject(o, F[k].k, F[k].v); if (it->shape) cJSON_AddNumberToObject(o, "shape", it->shape);
    cJSON_InsertItemInArray(its, 0, o); while (cJSON_GetArraySize(its) > LIST_ITEMS) cJSON_DeleteItemFromArray(its, LIST_ITEMS); }
  if (all) store_root_set_node("listAll", a); else store_set_node("myLists", a); }
void lists_delete(int i) { if (i < 0 || i >= lists_n()) return; cJSON *a = copy(); cJSON_DeleteItemFromArray(a, i); store_set_node("myLists", a); }
int lists_items(int i, ItemList *out) {
  memset(out, 0, sizeof *out); int n = lists_count(i); if (!n || !(out->items = calloc((size_t)n, sizeof(Item)))) return 0; const cJSON *e;
  cJSON_ArrayForEach(e, js_arr(at(i), "items")) { if (out->n >= n) break; Item *it = &out->items[out->n++]; snprintf(it->id, sizeof it->id, "%s", js_str(e, "id", "")); snprintf(it->type, sizeof it->type, "%s", js_str(e, "type", "movie")); snprintf(it->name, sizeof it->name, "%s", js_str(e, "name", ""));
    snprintf(it->poster, sizeof it->poster, "%s", js_str(e, "poster", "")); snprintf(it->background, sizeof it->background, "%s", js_str(e, "bg", "")); snprintf(it->logo, sizeof it->logo, "%s", js_str(e, "logo", "")); snprintf(it->metaLine, sizeof it->metaLine, "%s", js_str(e, "meta", "")); it->shape = (int)js_num(e, "shape", 0); }
  out->total = out->n; return out->n; }
