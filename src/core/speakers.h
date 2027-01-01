/* Who is talking, as subtitles for the hard of hearing tell it: "MARIO: Where were you?", "[Mario] Here." Read out of the
   lines of the last minutes and matched with the parts of the title's cast. No drawing */
#ifndef SB_SPEAKERS_H
#define SB_SPEAKERS_H
#define SPK_MAX 24
typedef struct { struct { char name[40]; double at; } s[SPK_MAX]; int n; } Speakers;
int    speaker_of(const char *line, char *out, int cap);        /* the name a line starts with; 0 none */
void   speakers_add(Speakers *s, const char *lines, double at); /* a subtitle's lines (one a row), shown at that time */
int    speaker_is(const char *speaker, const char *role);       /* the part "Dr. Mario Rossi" is who "ROSSI" names */
double speakers_last(const Speakers *s, const char *role);      /* when the part was last heard, -1 never */
#endif
