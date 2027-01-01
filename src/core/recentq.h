/* The last searches of this profile ("recentSearch", on this TV): what was typed for a title that was then opened, its
   last word made whole from that title ("harry pot" is kept as "Harry Potter"). The latest first, each once */
#ifndef SB_RECENTQ_H
#define SB_RECENTQ_H
#include <stddef.h>
#define RECENTQ_MAX 8
int  recentq_list(char out[][128], int max);
void recentq_words(const char *q, const char *title, char *out, size_t cap); /* the words to keep; title: what was opened ("" none) */
void recentq_add(const char *q, const char *title);
void recentq_clear(void);
#endif
