/* "Where were we?": a series taken up again after a while. Before the episode starts, what happened in the one before it
   (its plot, as the series' page has it) on a card over the held film; it goes on by itself after the time to read it, or
   at OK. Settings > Playback: after how long ("recapAfter", days, 0 never). And a film or an episode resumed starts a few
   seconds before where it was left, more of them the longer ago that was ("resumeBack") */
#ifndef SB_RECAP_H
#define SB_RECAP_H
#define RECAP_DEF "14"
enum { RECAP_NONE = 0, RECAP_GO, RECAP_START /* this episode from its beginning */, RECAP_CLOSE };
int    recap_days(void);
int    recap_due(double last, double now);          /* last: when the series was last watched (0 not known) */
double recap_back(double last, double now);         /* how many seconds earlier a resume starts */
void   recap_open(const char *ep, const char *plot, const char *stopped, double now); /* "S1 E4 · Its name"; stopped: "" or where the episode was left, and then it can start over */
void   recap_close(void);
int    recap_on(void);
int    recap_key(int k);                            /* (already mirrored right to left) RECAP_* */
int    recap_ptr(float x, float y, int down);
int    recap_tick(float dt, double now);
void   recap_draw(void);
#endif
