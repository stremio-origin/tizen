/* Discover as folders: the wall of them (what the Discover tab opens) and an open one, its catalogs as rows. */
#ifndef SB_SCREEN_FOLDERS_H
#define SB_SCREEN_FOLDERS_H
#include "core/app.h"
extern Screen foldScreen;   /* the wall */
extern Screen folderScreen; /* a folder open: params, a Fold (core/folders.h); NULL, the one it had */
int folder_open_item(const Item *it); /* an addon's folder met in a row (Home): opened as one; 0 when it is not one */
#endif
