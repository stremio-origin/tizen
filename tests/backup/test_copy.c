/* tests/backup: a profile's copy made and put back (src/core/backup.c), with the real store */
#include "core/backup.h"
#include "core/json.h"
#include "core/store.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
Uint32 SDL_GetTicks(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (Uint32)(t.tv_sec * 1000 + t.tv_nsec / 1000000); }
void plat_thread_background(int n) { (void)n; }
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)

static void t_copy(void) {
  store_set("seekStep", "15"); store_set("bingeWatch", "true"); store_set_node("livePins", cJSON_Parse("[{\"id\":\"1\",\"name\":\"Per \\\"dopo\\\" \xc3\xa8\",\"items\":[{\"id\":\"tt1\"}]}]")); store_set_node("lib", cJSON_Parse("{\"tt1\":{}}")); store_set_node("streams", cJSON_Parse("{\"tt1\":{\"url\":\"https://x/SECRET\"}}")); store_set("authKey", "SECRET"); store_set_node("tasteMarks", cJSON_Parse("{\"tt1\":{\"m\":3,\"t\":1798765432.25}}"));
  CHECK(backup_key_ok("seekStep", 1) && !backup_key_ok("authKey", 1) && !backup_key_ok("streams", 0) && backup_key_ok("lib", 0) && !backup_key_ok("lib", 1) && !backup_key_ok("profiles", 0), "what goes in one"); char *t = backup_make("Anna", "2027-01-31", 1), *o = backup_make("Sara", "2027-01-31", 0); CHECK(t && !strstr(t, "SECRET") && !strstr(t, "\"lib\"") && strstr(o, "\"lib\""), "no secrets");
  store_set("seekStep", "5"); store_set("bingeWatch", "false"); store_remove("livePins"); store_remove("tasteMarks"); int n = 0; CHECK(backup_take(t, 1, &n) == BACKUP_OK && n >= 4 && !strcmp(store_get("seekStep", ""), "15") && !strcmp(store_get("bingeWatch", ""), "true"), "put back: %d", n); CHECK(!strcmp(js_str(cJSON_GetArrayItem(store_node("livePins"), 0), "name", ""), "Per \"dopo\" \xc3\xa8") && js_num(js_obj(store_node("tasteMarks"), "tt1"), "t", 0) == 1798765432.25, "whole");
  store_remove("lib"); CHECK(backup_take(o, 1, NULL) == BACKUP_OK && !store_node("lib"), "another person's library never over the account's"); char *x = strdup(t), *q = strstr(x, "\"15\""); q[1] = '9'; CHECK(backup_take(x, 1, NULL) == BACKUP_BROKEN, "changed"); x[strlen(x) / 2] = 0; CHECK(backup_take(x, 1, NULL) == BACKUP_BROKEN, "cut short"); CHECK(!strcmp(store_get("seekStep", ""), "15"), "nothing touched");
  CHECK(backup_take("ciao", 1, NULL) == BACKUP_OTHER && backup_take("{\"a\":1}", 1, NULL) == BACKUP_OTHER && backup_take("", 1, NULL) == BACKUP_OTHER && backup_take(NULL, 1, NULL) == BACKUP_OTHER && backup_take("[]", 1, NULL) == BACKUP_OTHER, "something else");
  store_remove("tasteMarks"); free(t); t = backup_make("Anna", "2027-01-31", 1); store_set_node("tasteMarks", cJSON_Parse("{\"tt2\":{\"m\":1}}")); CHECK(backup_take(t, 1, NULL) == BACKUP_OK && !store_node("tasteMarks") && !strcmp(store_get("authKey", ""), "SECRET"), "what the copy has not goes, the rest stays"); free(t); free(o); free(x); }
int main(void) { static char d[] = "/tmp/sb_backup_XXXXXX"; store_init(mkdtemp(d)); t_copy(); printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
