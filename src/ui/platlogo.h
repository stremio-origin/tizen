/* A streaming service's own logo on its tile (Settings: "platTiles"): in a corner cut across the tile, or opening out
   over the tile when the highlight comes on it: its mark, then its name, once, and it stays there. Drawn from outlines
   (assets/icons.plats.json), sharp at any size and nothing to fetch; a service without one shows its name's letters. */
#ifndef SB_PLATLOGO_H
#define SB_PLATLOGO_H
#include <stdint.h>
enum { PLT_CORNER, PLT_PLAY, PLT_NONE };
#define PLAT_PLAY_S 1.9f /* what the opening asks for, in seconds */
int  plat_tiles(void);   /* the setting */
/* name: the service's, as core/folders.c spells it; tint: for one without a logo */
void plat_corner(const char *name, uint32_t tint, float x, float y, float w, float h);
void plat_play(const char *name, uint32_t tint, float x, float y, float w, float h, float r, float t, float a); /* t: 0..1 of the opening; a: how much of it covers the tile */
void plat_sample(const char *v, float x, float y, float w, float h, float t, float a); /* a made-up tile as the choice v of the setting shows it, t seconds after the highlight came (Home Studio) */
#endif
