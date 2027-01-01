/* A scene during or after a film's credits, as TMDB's keywords say it (the person's own key; not every film is marked) */
#ifndef SB_STINGER_H
#define SB_STINGER_H
enum { STING_DURING = 1, STING_AFTER = 2 };
int         stinger_of(const char *type, const char *imdb); /* the two above, 0 none said; -1 on its way (or not to be had now) */
const char *stinger_words(int s);                          /* "A scene after the credits" */
#endif
