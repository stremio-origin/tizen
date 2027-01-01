#!/bin/bash
# tests/stinger/run.sh : the scene after the credits (src/core/stinger.c), and its words in every language that has them
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build"
python3 - "$ROOT" <<'P'
import glob,json,sys
r=sys.argv[1]; L=sorted(glob.glob(r+'/assets/i18n/*.stinger.json')); K=set(json.load(open(r+'/assets/i18n/it.stinger.json',encoding='utf-8'))); assert len(L)==6,L
for f in L: assert set(json.load(open(f,encoding='utf-8')))==K,f
src=''.join(open(r+'/src/'+f,encoding='utf-8').read() for f in ['core/stinger.c','screens/player.c']); assert all('T("'+k+'")' in src for k in K)
P
cc -std=gnu11 -D_GNU_SOURCE -Wall -Wextra -Wno-unused -Wno-unused-parameter -Wno-misleading-indentation -Wno-format-truncation -Wno-missing-field-initializers -Wno-deprecated-declarations -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} \
  -I"$ROOT/tests/profiles/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" -include "$ROOT/src/core/net.h" "$ROOT/tests/stinger/test_stinger.c" "$ROOT"/src/core/{stinger,store}.c "$ROOT/third_party/cjson/cJSON.c" -lz -lm -lpthread -o "$ROOT/build/stinger_test"
"$ROOT/build/stinger_test"
