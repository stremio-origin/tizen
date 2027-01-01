/* Typing from the phone, wherever a letter board is up, as Search has it: a code beside the letters; what is typed on the
   phone is on the TV at once */
#ifndef SB_PHONETYPE_H
#define SB_PHONETYPE_H
#include <stddef.h>
#define PHONETYPE_H 132.0f
typedef struct { int ok, known, seq; double askAt, readAt, keepAt; char url[300]; } PhoneType;
void phonetype_open(PhoneType *p);                            /* the field comes up: what was typed before stays out */
int  phonetype_tick(PhoneType *p, char *out, size_t cap);     /* every frame while it is up; 1: out is the whole text now on the phone */
void phonetype_draw(const PhoneType *p, float x, float y, float w); /* the code and its words, PHONETYPE_H tall; nothing with no network */
#endif
