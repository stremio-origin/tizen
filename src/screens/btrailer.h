/* The background trailer behind the boards, drawn: bgtrailer.c decides when it plays, this plays it through
   the video backend and gives the look its numbers. When it starts, the backdrop pushes in 2.5% and fades off
   the video (1.2 s), which is framed at that same zoom, while the page melts (0.9 s); when it stops, the picture
   fades back over it (0.45 s), the video goes and the picture eases back to its own framing. */
#ifndef SB_BTRAILER_H
#define SB_BTRAILER_H
#include "core/trailer.h"
#include "core/trzoom.h"
void  btr_init(void);
void  btr_tick(float dt);     /* once a frame, from the app */
void  btr_handover(void);     /* play pressed: the player's art comes over the trailer, then it is let go */
int   btr_handing(void);
void  btr_key(int arrow);     /* any key or pointer action (arrow: a move to another title) */
void  btr_release(void);      /* the player is about to load: the decoder is let go now */
/* full screen (Play/Pause while one plays on Home): the player takes it as it plays, and Back gives it back the same way */
const Trailer *btr_handoff(void);        /* what plays, for the player; NULL when none does. Nothing is loaded again */
int   btr_handed(void);                  /* the player has it: the page over it fades off */
void  btr_handed_now(const Trailer *t);  /* in another language now: Back brings that one back */
int   btr_can_return(const char *id);    /* that title's trailer can go back behind Home as it plays */
int   btr_take_back(const char *id, int landed); /* landed: its picture is in its place on the page already */
int   btr_zoom_from(TzGeom *g);          /* where its picture is on the page (0: not known, no zoom); 2 in a poster, 1 behind the page */
void  btr_return_begin(void);            /* Back pressed full screen: the page as it was with it playing, for the player to zoom out onto; its sound to Home's level */
void  btr_return_off(void);              /* it won't come back after all (it ended on the way) */
int   btr_back(int repeat);              /* Back on the page: stops the one playing where it is, or goes on with it; 0: not for it */
int   btr_halted(void);
void  btr_hint_draw(void);               /* over the page: the key that opens it full screen, for its first seconds */
int   btr_owns(void);         /* the decoder holds the trailer */
int   btr_under(void);        /* the video shows through: the window is cleared transparent, the backdrop over it */
int btr_playing(void);
void btr_volume_apply(void); /* the trailer playing takes the volume setting now */  /* a background trailer is up and playing (not on its way out) */
unsigned btr_hold_gen(void); /* a key stopped the trailer: the backdrop generation it stopped at (that one is not shown again), else 0 */
float btr_cover(void);        /* 1 = the picture covers the video, 0 = the video is uncovered */
float btr_zoom(void);         /* the backdrop's scale (1 .. 1.025), around (960, 400) */
float btr_melt(void);
float btr_card_k(const char *id);
const char *btr_card_title(void); /* the title whose card is grown (growing or shrinking back), "" none */
float btr_card_any(void);
int   btr_card_closing(void);   /* the grown card on its way back to the poster */         /* how far a card is grown, whichever (the others dim with it) */ /* in the poster (Settings): how far that title's poster has grown into its trailer's card, 0..1 */         /* 0..1: the page's dim while it plays */
void  btr_cast_hold(double secs); /* a phone is about to play here: no background trailer for that long (one playing gives way), until the player opens or a key is pressed */
#endif
