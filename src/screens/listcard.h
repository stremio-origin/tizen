/* "Add to a list": the person's own lists (core/lists.h) with a check on the ones a title is in: OK puts it in or takes
   it out, Right goes to the list's bin (asked twice), the last line makes a new list: a name ready to take, or typed */
#ifndef SB_LISTCARD_H
#define SB_LISTCARD_H
#include "core/app.h"
#include "core/stremio.h"
void listcard_open(const Item *it);
extern Screen listScreen;
#endif
