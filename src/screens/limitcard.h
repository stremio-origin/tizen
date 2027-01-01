/* A Kids profile's time for today is over (core/kidstime.h): the card that says so, over the page the film was left for. A
   grown-up can give half an hour more, with the main profile's code */
#ifndef SB_LIMITCARD_H
#define SB_LIMITCARD_H
#include "core/app.h"
extern Screen limitScreen;
void limitcard_open(int minutes);   /* how many a day */
#endif
