#include "platform/tizen/title_request.h"
#include <assert.h>
#include <string.h>

int main(void) {
  char target[SB_TITLE_URI_SIZE] = "";
  const char *movie = "stremio:///detail/movie/tt1254207";
  sb_host_title(movie);
  tizen_take_title(target);
  assert(!strcmp(target, movie));
  target[0] = 0;
  tizen_take_title(target);
  assert(!target[0]);

  sb_host_title(movie);
  sb_host_title("{\"values\":\"stremio:///detail/series/tt123/tt123:2:3\"}");
  tizen_take_title(target);
  assert(!strcmp(target, "stremio:///detail/series/tt123/tt123:2:3"));

  const char *bad[] = { "https://example.org", "stremio:///detail/movie/",
    "stremio:///detail/series/id/../../path", "stremio:///detail/movie/id?token=x",
    "{\"values\":false}", "{\"devPlay\":\"https://example.org\"}", "{",
    "{\"values\":\"stremio:///detail/movie/id\\u0000ignored\"}" };
  for (size_t i = 0; i < sizeof bad / sizeof *bad; i++) {
    strcpy(target, movie);
    sb_host_title(bad[i]);
    tizen_take_title(target);
    assert(!strcmp(target, movie));
  }
}
