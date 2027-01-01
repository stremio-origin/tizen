#!/bin/bash
# tests/filler/run.sh : an anime's filler episodes (src/core/filler.c), and its words in every language that has them
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build/filler"
python3 - "$ROOT" <<'P'
import glob,json,re,sys
r=sys.argv[1]; L=sorted(glob.glob(r+'/assets/i18n/*.filler.json')); K=set(json.load(open(r+'/assets/i18n/it.filler.json',encoding='utf-8'))); assert len(L)==6,L
for f in L:
    d=json.load(open(f,encoding='utf-8')); assert set(d)==K,f
    assert all(set(re.findall(r'\{\w+\}',k))==set(re.findall(r'\{\w+\}',d[k])) for k in K),f
src=''.join(open(r+'/src/'+f,encoding='utf-8').read() for f in ['screens/detail.c','screens/player.c','screens/settings.c']); assert all('"'+k+'"' in src for k in K)
P
cc -std=gnu11 -D_GNU_SOURCE -Wall -Wextra -Wno-unused -Wno-unused-parameter -Wno-misleading-indentation -Wno-format-truncation -Wno-missing-field-initializers -Wno-deprecated-declarations -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} \
  -I"$ROOT/tests/profiles/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" -include "$ROOT/src/core/net.h" "$ROOT/tests/filler/test_filler.c" "$ROOT/src/core/filler.c" "$ROOT/src/core/store.c" "$ROOT/third_party/cjson/cJSON.c" -lz -lm -lpthread -o "$ROOT/build/filler/test"
"$ROOT/build/filler/test"
# the list as published, when it can be had: a known series' numbers
if curl -fsSL -m 20 -o "$ROOT/build/filler/v1.json" https://raw.githubusercontent.com/TeoVecioITA/tizen/filler/v1.json; then "$ROOT/build/filler/test" "$ROOT/build/filler/v1.json"; fi
