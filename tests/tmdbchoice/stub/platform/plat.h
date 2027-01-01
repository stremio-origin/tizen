/* the test's own: core/tmdb.c asks the platform for one thing only, and SDL is not needed for it */
#ifndef SB_PLAT_H
#define SB_PLAT_H
void plat_thread_background(int nice);
#endif
