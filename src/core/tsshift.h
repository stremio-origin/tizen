/* The sound of an MPEG-TS stream moved in time against its picture: every packet that starts a piece of sound has its
   times rewritten on the way through, nothing is decoded. For the TVs whose player has no audio offset of its own.
   Positive: the sound later */
#ifndef SB_TSSHIFT_H
#define SB_TSSHIFT_H
typedef struct { long long by; /* in 90 kHz ticks */ int n; unsigned char part[188]; /* a packet cut between two writes */ } TsShift;
void tsshift_init(TsShift *t, double seconds);
int  tsshift_feed(TsShift *t, const unsigned char *in, int n, unsigned char *out); /* out: room for n + 188; the bytes put there (whole packets) */
#endif
