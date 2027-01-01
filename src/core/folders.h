/* Discover's folders: what the installed catalogs are about, a folder each. The collections made in an addon (a catalog
   of type "collection", as AIOMetadata serves them) come first, as their owner arranged them; without any, the streaming
   services and the anime lists are found among the catalogs themselves. Then the genres, then what each addon has besides.
   A folder only names its catalogs (by their places in the addon list): nothing is asked here. Main thread only. */
#ifndef SB_FOLDERS_H
#define SB_FOLDERS_H
#include <stdint.h>
#include "core/stremio.h"
#include "cJSON.h"

typedef struct { int ai, ci; char genre[48], name[96], type[16]; } FoldSrc; /* a catalog: the addon's place, the catalog's in it */
typedef struct { char name[96], id[SB_ID], art[512], bg[512]; int shape, ai; uint32_t tint; const char *plat; FoldSrc *src; int n; } Fold; /* plat: the streaming service it is, by its name in folders.c, or NULL */ /* id: an addon's own folder, its contents asked for with fold_meta; else src */
enum { FS_COLL, FS_PLAT, FS_ANIME, FS_GENRE, FS_ADDON };
typedef struct { int kind, ai, ci; char title[96]; Fold *f; int n, asked; } FoldSec; /* FS_COLL: its folders come with fold_fill (ai, ci: the catalog that lists them) */

unsigned folds_gen(void);                       /* goes up each time they are made again: what was read before is gone */
int  folds_refresh(void);                        /* made again when the addons, their catalogs or the language changed: 1 when so */
FoldSec *folds(int *n);
void fold_fill(FoldSec *s, const ItemList *l);   /* a collection's folders, as its catalog lists them */
int  fold_meta(const cJSON *meta, int ai, Fold *f, Fold **subs, int *nsubs); /* an addon's folder in full: its catalogs into f, the folders in it; how many of both */
void fold_copy(Fold *to, const Fold *from);
void fold_free(Fold *f);
void folds_free(Fold *f, int n);
void fold_row_title(const Fold *f, const FoldSrc *s, char *out, size_t cap); /* "Popular · Films"; the folder's own name left out */
#endif
