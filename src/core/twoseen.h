/* "Pick for me" for two: what another profile of this account has already seen or does not want, and what its taste picked
   (its own library and marks, and the picks kept for it). Read once when it is asked; nothing of it is changed */
#ifndef SB_TWOSEEN_H
#define SB_TWOSEEN_H
#include "cJSON.h"
void two_open(const char *pid);          /* "" nobody else */
void two_take(cJSON *tree, cJSON *pool); /* (both taken; for the tests) */
int  two_on(void);
int  two_out(const char *id);            /* started, watched, or "Not for me" */
int  two_likes(const char *id);          /* among the picks of its taste */
#endif
