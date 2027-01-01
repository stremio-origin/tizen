#!/bin/bash
# tests/again/run.sh : a series watched again from its first episode, its marks kept, on the library's own code
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build/again"
python3 - "$ROOT" <<'P'
import glob,json,os,re,sys
r=sys.argv[1]; rd=lambda f: open(r+'/src/'+f,encoding='utf-8').read()
# the library's own code: its marks, a series' place and watching it again
def part(s,a,b): i=s.index(a); return s[i:s.index(b,i)]
s=rd('core/stremio.c')
open(r+'/build/again/library.h','w',encoding='utf-8').write(part(s,'static void now_iso(','/* ---- account')+part(s,'static char progId[','/* the watched bitfield')+part(s,'static int cmp_vid(',"/* the series' episode list from the memory"))
P
W="-Wall -Wextra -Wno-unused -Wno-unused-parameter -Wno-misleading-indentation -Wno-format-truncation -Wno-missing-field-initializers -Wno-deprecated-declarations"
cc -std=gnu11 -D_GNU_SOURCE $W -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} -I"$ROOT/build/again" -I"$ROOT/tests/profiles/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" -include "$ROOT/src/core/net.h" "$ROOT/tests/again/test_logic.c" \
  "$ROOT/src/core/again.c" "$ROOT/src/core/store.c" "$ROOT/third_party/cjson/cJSON.c" -lz -lm -lpthread -o "$ROOT/build/again/logic"
"$ROOT/build/again/logic"
