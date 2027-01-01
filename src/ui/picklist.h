/* Many choices to pick one from, in a grid, some of them behind a list of groups at its side (Discover's catalogs, by the
   addon they come from): which show, where the highlight goes with each arrow, how far the grid is scrolled. Nothing here
   draws (screens/catpick.c does). */
#ifndef SB_PICKLIST_H
#define SB_PICKLIST_H
#define PL_MAX 256
#define PL_GROUPS 64
typedef struct {
  int n, cols, side;            /* side: the groups' list is there (two groups or more) */
  short grp[PL_MAX];            /* each choice's group, 1..ng */
  int ng, count[PL_GROUPS + 1]; /* how many a group has; [0]: all */
  int inSide, g;                /* the highlight is on the groups; the group shown (0: all) */
  int ns; short shown[PL_MAX];  /* the choices shown, in order, */
  int at;                       /* and which of them the highlight is on */
} PickList;
/* names: each choice's group by its name (NULL: no groups); cur: the choice in use, the highlight starts on it */
void pl_init(PickList *p, const char *(*group)(int i, void *ud), void *ud, int n, int cols, int cur);
int  pl_first_of(const PickList *p, int g);     /* a group's first choice (its name is the group's) */
void pl_group(PickList *p, int g);              /* a group shown; the highlight on the same choice when it is in it, else on its first */
int  pl_move(PickList *p, int dx, int dy);      /* an arrow; 0: nothing that way */
int  pl_choice(const PickList *p);              /* the choice the highlight is on in the grid; -1: none */
void pl_point(PickList *p, int choice);         /* the pointer on a choice shown */
/* the first line drawn, moving as little as shows line whole with one beside it: lines in all, view of them fit */
float pl_scroll(float cur, int line, int lines, float view);
#endif
