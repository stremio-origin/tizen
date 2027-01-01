/* What a tab of the top bar shows (Settings: "topBar"): its word, its icon, or the icon and the word. Going from one to
   another the tabs' content fades and their widths follow, a quarter of a second. */
#ifndef SB_NAVTAB_H
#define SB_NAVTAB_H
#include <stdint.h>
#define NAVTAB_N 3
#define NAVTAB_PX 32     /* the words */
#define NAVTAB_IC 34.0f  /* the icons */
#define NAVTAB_GAP 18.0f /* between two tabs */
int  navtab_tick(float dt); /* 1 while it is changing: lay the bar out again */
/* the tabs side by side round the middle of the screen, in room units at most (tighter when their words are long); x, w
   by tab, not by place: right to left the first stands last */
void navtab_layout(const char *const label[NAVTAB_N], const int bold[NAVTAB_N], float room, int rtl, float x[NAVTAB_N], float w[NAVTAB_N]);
/* tab i in its place; bold 0..1 (the tab in use, crossfaded) */
void navtab_draw(int i, const char *label, float x, float w, int rtl, float bold);
#endif
