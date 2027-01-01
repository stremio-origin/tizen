/* A film waited for (core/watchfor.h) can be watched: a card over the page with its poster and two answers. Watch now
   plays its best source over the film's own page, which is where the player closes to; Later closes the card. It waits
   for a page with nothing over it and a remote nobody is pressing, and stays until it is answered */
#ifndef SB_WAITCARD_H
#define SB_WAITCARD_H
#include "core/app.h"
extern Screen waitScreen;
void waitcard_ask(const Item *film);  /* as soon as there is a calm moment */
void waitcard_open(const Item *film); /* now */
void waitcard_tick(void);             /* each frame, open or not */
int  waitcard_busy(void);             /* one is open, or waits for its moment */
#endif
