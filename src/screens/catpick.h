/* A page over the screen to pick one of many from: Discover's catalogs (their addons listed at the side), its types and
   genres. Up / Down / Left / Right, OK picks, Back leaves it as it was. */
#ifndef SB_CATPICK_H
#define SB_CATPICK_H
typedef struct { char title[96], group[64], note[64]; } CatPick; /* group: the addon ("": none); note: a word under the title */
CatPick *catpick_room(int n);  /* the choices to fill in, n of them (PL_MAX at most); its own memory */
void catpick_open(const char *heading, int n, int cur, int channels, void (*pick)(int i)); /* channels: CH + / - steps through these from the page: said at its foot */
int  catpick_is_open(void);
#endif
