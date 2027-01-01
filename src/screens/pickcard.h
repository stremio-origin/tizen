/* "Pick for me" (core/pickme.h): a card over Discover. What is asked first (film or series, the time, a genre: OK takes
   a choice and goes on to the next), then the title found, to open or to change for another. Opened from the pill by
   Discover's first title; back from the title's page it is where it was. */
#ifndef SB_PICKCARD_H
#define SB_PICKCARD_H
#include "core/app.h"
void pickcard_open(void);
extern Screen pickScreen;
#endif
