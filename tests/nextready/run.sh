#!/bin/bash
# tests/nextready/run.sh : the next episode's source made ready while this one ends (the player's own code)
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build/nextready"
python3 - "$ROOT" <<'P'
import sys
r=sys.argv[1]; p=open(r+'/src/screens/player.c',encoding='utf-8').read(); i=p.index('static struct { char vid[SB_VID], src[SB_URL_MAX]')
open(r+'/build/nextready/ready.h','w',encoding='utf-8').write(p[i:p.index('static void go_next(void) {',i)])
P
cc -std=gnu11 -D_GNU_SOURCE -Wall -Wextra -Wno-unused -Wno-unused-parameter -Wno-misleading-indentation -Wno-format-truncation -Wno-missing-field-initializers -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} \
  -I"$ROOT/build/nextready" -I"$ROOT/tests/profiles/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" "$ROOT/tests/nextready/test_ready.c" "$ROOT/third_party/cjson/cJSON.c" -lm -o "$ROOT/build/nextready/test"
"$ROOT/build/nextready/test"
