/* what core/mkvsubs.c asks of the platform, for the host test */
#ifndef SB_PLAT_H
#define SB_PLAT_H
static inline void plat_thread_background(int nice) { (void)nice; }
#endif
