#!/bin/bash
# tests/tsshift/run.sh: the sound of a stream moved (src/core/tsshift.c), checked with ffprobe: for every kind of sound the
# converter passes on, each of its times moved by exactly the delay, the picture's not touched, everything still decoding
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; W="$ROOT/build/tsshift"; mkdir -p "$W"
cc -std=gnu11 -Wall -Wextra -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} -I"$ROOT/src" "$ROOT/tests/tsshift/test_tsshift.c" -lm -o "$W/test"
times() { ffprobe -v error -select_streams "$2" -show_entries packet=pts,dts,size -of csv=p=0 "$1"; }
fails=0; n=0
for c in ac3 eac3 aac mp2 dca truehd; do
  ffmpeg -v error -y -f lavfi -i testsrc=s=320x180:r=24:d=8 -f lavfi -i sine=f=440:r=48000:d=8 -c:v libx264 -bf 2 -g 48 -pix_fmt yuv420p -c:a $c -strict -2 -ac 2 -output_ts_offset 10 -f mpegts "$W/$c.ts"
  for d in 0.05 -0.05 0.35 -2 2; do
    n=$((n + 1)); "$W/test" "$W/$c.ts" "$W/o.ts" "$d" "$n"
    [ "$(stat -c %s "$W/$c.ts")" = "$(stat -c %s "$W/o.ts")" ] || { echo "FAIL $c $d: another size"; fails=$((fails + 1)); }
    times "$W/$c.ts" v > "$W/v0"; times "$W/o.ts" v > "$W/v1"; times "$W/$c.ts" a > "$W/a0"; times "$W/o.ts" a > "$W/a1"
    cmp -s "$W/v0" "$W/v1" || { echo "FAIL $c $d: the picture moved"; fails=$((fails + 1)); }
    python3 - "$W/a0" "$W/a1" "$d" "$c" <<'P' || fails=$((fails + 1))
import sys
a,b=[[l.strip().split(',') for l in open(f) if l.strip()] for f in sys.argv[1:3]]; by=round(float(sys.argv[3])*90000)
bad=[(x,y) for x,y in zip(a,b) if x[2]!=y[2] or any(p!='N/A' and int(q)-int(p)!=by for p,q in zip(x[:2],y[:2]))]
ok=len(a)==len(b)>20 and not bad and any(x[0]!='N/A' for x in a)
if not ok: print('FAIL',sys.argv[4],sys.argv[3],len(a),len(b),bad[:3])
sys.exit(not ok)
P
    ffmpeg -v error -xerror -i "$W/o.ts" -map 0:v -map 0:a -f null - || { echo "FAIL $c $d: does not decode"; fails=$((fails + 1)); }
  done; done
"$W/test" "$W/ac3.ts" "$W/o.ts" 0 99; cmp "$W/ac3.ts" "$W/o.ts" || fails=$((fails + 1))
echo "$n delays, $fails failed"; [ "$fails" = 0 ]
