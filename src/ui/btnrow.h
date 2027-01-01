/* A card's answers: a row of pills, the accent gliding to the one in focus. The first can count down by itself (it fills
   as the time goes). Laid out from where reading starts; right to left it is mirrored, and so are the keys it is given */
#ifndef SB_BTNROW_H
#define SB_BTNROW_H
#include "core/anim.h"
#define BTNROW_MAX 4
typedef struct { int n, sel; char lb[BTNROW_MAX][80]; const char *ic[BTNROW_MAX]; unsigned char red[BTNROW_MAX]; Tween r; float x[BTNROW_MAX], w[BTNROW_MAX], y, h; } BtnRow;
void  btnrow_clear(BtnRow *b);
void  btnrow_add(BtnRow *b, const char *label, const char *icon);
void  btnrow_red(BtnRow *b, int i);              /* this one in red, in focus or not: what asks for a grown-up, or cannot be undone */
int   btnrow_key(BtnRow *b, int k);              /* K_LEFT / K_RIGHT (already mirrored); 0 at the row's end */
int   btnrow_ptr(BtnRow *b, float x, float y);   /* the one under the pointer (in focus from now), -1 */
void  btnrow_tick(BtnRow *b, float dt);
float btnrow_width(const BtnRow *b);
void  btnrow_draw(BtnRow *b, float x, float y, float h, float fill); /* x: its left edge; fill: 0..1 of the first one's countdown, below 0 none */
#endif
