/* A night in a row (core/tonight.h): its titles with the hour each starts, when it all ends; OK on one picks it up (Up and
   Down move it, OK puts it down), Right is its bin, "Start now" plays the first */
#ifndef SB_NIGHTCARD_H
#define SB_NIGHTCARD_H
#include "core/app.h"
#include "core/stremio.h"
void nightcard_open(const Item *add); /* NULL: only shown */
extern Screen nightScreen;
#endif
