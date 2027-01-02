#include "platform/tizen/preview.h"
#include "platform/tizen/title_request.h"
#include "core/stremio.h"
#include "core/store.h"
#include "core/profiles.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static Item cards[] = {
  {.cw=1,.id="tt1254207",.videoId="tt1254207",.type="movie",.name="Origin card test",.progress=1.f/3,.left=2,.poster="https://private.invalid/token"},
  {.cw=1,.id="custom:private",.type="movie",.name="private"},
  {.cw=1,.id="tt2",.type="series",.videoId="tt2:1:2?secret",.name="private"},
  {.cw=1,.id="tt0944947",.type="series",.videoId="tt0944947:2:3",.name="Origin episode test",.progress=.5f,.left=10},
  {.cw=1,.id="tt333",.type="movie",.name="Fraction only",.progress=.25f},
  {.cw=1,.id="tt444",.type="movie",.name="Fourth"}
};
static Profile profile;
static int count=1, share, used, signed_in=1, writes, reads, size=4;
static unsigned revision;
static cJSON *result;
int profiles_on(void){return signed_in;}
int sb_signed_in(void){return signed_in;}
int profiles_is_main(void){return 1;}
int profiles_count(void){return count;}
const Profile *profiles_get(const char *id){assert(!strcmp(id,PROF_MAIN));return &profile;}
unsigned store_serial(void){return revision;}
const char *store_get(const char *key,const char *fallback){
  return (!strcmp(key,TV_PREVIEW_KEY)?share:used)?"true":fallback;
}
void store_set(const char *key,const char *value){assert(strcmp(key,TV_PREVIEW_KEY));used=!strcmp(value,"true");revision++;}
int lib_cw_items(ItemList *out){reads++;out->items=cards;out->n=size;return size;}
void itemlist_clear(ItemList *list){list->items=NULL;}
static void capture(const char *json){
  assert(!strstr(json,"private")&&!strstr(json,"secret"));
  cJSON_Delete(result);
  result=cJSON_Parse(json);
  assert(result);
  writes++;
  if(writes==1 || strstr(json,"Featured movie")) puts(json);
}
#define FIELD cJSON_GetObjectItemCaseSensitive
static cJSON *tiles(void){return FIELD(cJSON_GetArrayItem(FIELD(result,"sections"),0),"tiles");}
static void tick(unsigned ms){revision++;preview_tick(ms,1,0);}
static void cleared(void){assert(cJSON_GetArraySize(FIELD(result,"sections"))==0);}
static void mixed_preview(void){
  cJSON *featured = cJSON_Parse(
    "[{\"title\":\"Featured\",\"position\":1,\"tiles\":[{\"title\":\"Featured movie\","
    "\"image_url\":\"https://images.metahub.space/background/medium/tt333/img\","
    "\"image_ratio\":\"16by9\",\"action_data\":\"stremio:///detail/movie/tt333/tt333\","
    "\"position\":1,\"is_playable\":true,\"is_progress\":true,\"progress\":50}]}]");
  assert(featured);
  preview_set_other_sections(cJSON_Duplicate(featured,1));
  signed_in=1;
  for (int share_now=1; share_now>=0; --share_now) {
    share=share_now;
    tick(15-share_now);
    const cJSON *sections=FIELD(result,"sections");
    assert(cJSON_GetArraySize(sections)==1+share_now);
    assert(cJSON_Compare(cJSON_GetArrayItem(sections,0),cJSON_GetArrayItem(featured,0),1));
    if (share_now) {
      const cJSON *resume=cJSON_GetArrayItem(sections,1);
      assert(FIELD(resume,"position")->valueint==2);
      assert(cJSON_GetArraySize(FIELD(resume,"tiles"))==2);
    }
  }
  preview_set_other_sections(NULL);
  tick(16);
  cleared();
  cJSON_Delete(featured);
}
int main(void){
  sb_host_preview(capture);
  tick(0);
  assert(!writes&&!reads);
  share=1;revision++;preview_tick(1,0,0);
  assert(!writes&&!reads);
  tick(2);
  assert(writes==1&&cJSON_GetArraySize(tiles())==2);
  const cJSON *movie=cJSON_GetArrayItem(tiles(),0),*episode=cJSON_GetArrayItem(tiles(),1);
  assert(FIELD(movie,"duration")->valueint==180&&FIELD(movie,"playback")->valueint==60);
  char target[SB_TITLE_URI_SIZE]="";
  sb_host_title(FIELD(episode,"action_data")->valuestring);
  tizen_take_title(target);
  assert(!strcmp(target,"stremio:///detail/series/tt0944947/tt0944947:2:3"));
  preview_tick(3,1,1);
  assert(writes==1);
  profile.pin[0]='x';tick(4);cleared();
  profile.pin[0]=0;profile.kids=1;tick(5);cleared();
  profile.kids=0;count=2;tick(6);cleared();
  count=1;size=6;tick(7);
  assert(cJSON_GetArraySize(tiles())==3);
  assert(!FIELD(cJSON_GetArrayItem(tiles(),2),"duration"));
  size=0;preview_tick(8,1,1);cleared();
  size=4;tick(9);preview_tick(10,1,1);
  assert(cJSON_GetArraySize(tiles())==2);
  share=0;tick(11);cleared();
  share=1;tick(12);signed_in=0;tick(13);cleared();
  mixed_preview();
  cJSON_Delete(result);
}
