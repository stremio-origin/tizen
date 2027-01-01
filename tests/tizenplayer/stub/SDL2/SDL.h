/* what platform/tizen/video_tizen.c asks of SDL and of the host, for the host test */
#ifndef STUB_SDL_H
#define STUB_SDL_H
#include <stdint.h>
#include <time.h>
typedef uint32_t Uint32;
static inline Uint32 SDL_GetTicks(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); static time_t s0; if (!s0) s0 = t.tv_sec - 1; return (Uint32)((t.tv_sec - s0) * 1000 + t.tv_nsec / 1000000); }
void sbh_drawable(int *w, int *h); void *sbh_native_window(void); void sbh_trace(const char *a, const char *b); int sbh_newer(void); int sbh_clip_open(void);
#endif
