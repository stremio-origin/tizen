/* Watching a series again from its first episode without losing what was marked as watched: the library keeps every mark,
   and how far this second time has come is kept beside it, for this profile ("again": by series, the last episode seen
   this time). While one is on, the pages show that, not the library's marks. No drawing, no library */
#ifndef SB_AGAIN_H
#define SB_AGAIN_H
#include "cJSON.h"
#include <stddef.h>
#define AGAIN_MAX 40
typedef struct { char vid[96]; double off, dur; } AgainPlace; /* where the series was before (Continue Watching's): given back when it is stopped */
int  again_on(const char *id);
void again_start(const char *id, const AgainPlace *was);
int  again_stop(const char *id, AgainPlace *was);                 /* 1: it was on */
void again_mark(const char *id, const cJSON *videos, const char *vid, int on); /* on: up to that one (one already further on stays); off: from that one on not seen. A special: nothing */
int  again_map(const char *id, const cJSON *videos, int *flags, int max); /* 1: on, and flags[i] says it of every episode but the specials, left as they are */
const cJSON *again_first(const cJSON *videos, double nowMs);       /* the first episode, the specials left out; NULL none out yet */
int  again_last(const cJSON *videos, const char *vid, double nowMs); /* nothing out after that one */
int  again_special(const cJSON *v);
#endif
