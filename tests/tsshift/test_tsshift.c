/* tests/tsshift <in.ts> <out.ts> <seconds> <seed>: the stream through src/core/tsshift.c in writes of any size */
#include "core/tsshift.c"
#include <stdio.h>
#include <stdlib.h>
int main(int argc, char **argv) {
  if (argc < 5) return 2; FILE *i = fopen(argv[1], "rb"), *o = fopen(argv[2], "wb"); if (!i || !o) return 2; TsShift t; tsshift_init(&t, atof(argv[3])); srand((unsigned)atoi(argv[4]));
  for (;;) { int want = 1 + rand() % (rand() % 4 ? 32768 : 200); unsigned char *b = malloc((size_t)want), *w = malloc((size_t)want + 188); size_t n = fread(b, 1, (size_t)want, i); if (n) { int k = tsshift_feed(&t, b, (int)n, w); if (k % 188) return 3; fwrite(w, 1, (size_t)k, o); } free(b); free(w); if (!n) break; }
  fclose(i); fclose(o); return t.n ? 4 : 0; }
