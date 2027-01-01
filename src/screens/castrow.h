/* Who is in it: over the paused film, the people of the title (of this very episode, for a series) with their photo and
   the part they play; who spoke in the last minutes first, when the subtitles say who speaks (core/speakers.h). OK on
   someone: what else they were in. The people: TMDB's (core/credits.h), else the names the addon gives */
#ifndef SB_CASTROW_H
#define SB_CASTROW_H
#define CASTROW_MAX 40
typedef struct { char name[128], role[96], img[300], imdb[16]; int tid; double spoke; } CastWho; /* spoke: when, on the film's clock (-1 not heard) */
enum { CASTROW_NONE = 0, CASTROW_CLOSE, CASTROW_PICK };
void castrow_open(const char *sub);                 /* sub: the line under the title ("S1 E5 · Its name") */
void castrow_set(const CastWho *l, int n);          /* the people, once known (n 0: nobody listed): who spoke last goes first, the others in their order */
void castrow_close(void);
int  castrow_on(void);
int  castrow_loading(void);
CastWho *castrow_at(int i);                         /* one of them as set (a photo that comes later), NULL */
const CastWho *castrow_sel(void);
int  castrow_key(int k);                            /* (already mirrored right to left) CASTROW_* */
int  castrow_ptr(float x, float y, int down);
void castrow_tick(float dt);
void castrow_draw(void);
#endif
