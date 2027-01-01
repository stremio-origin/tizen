/* A copy of a profile, for after the app is installed again: its settings, the marks of its taste, its pinned channels;
   for a profile that is not the main one its library too (the main one's is the Stremio account's). Never a sign-in, a
   code, a key or an address of a source. Made and read on the phone's page (core/httpd.h "/backup"). Main thread */
#ifndef SB_BACKUP_H
#define SB_BACKUP_H
#include <stddef.h>
#define BACKUP_MAX (6 * 1024 * 1024)
enum { BACKUP_OK = 1, BACKUP_OTHER /* not one of ours */, BACKUP_BROKEN /* cut short or changed */ };
char *backup_make(const char *profile, const char *date, int main); /* the file's text (free) */
int   backup_take(const char *text, int main, int *n);              /* put back over what is here; n: how many things */
int   backup_key_ok(const char *k, int main);                       /* goes in a copy */
#endif
