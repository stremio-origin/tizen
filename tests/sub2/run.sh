#!/bin/bash
# tests/sub2/run.sh : subtitles in a second language: what shows at a time, the tab's lists, the language kept (the player's own functions, taken from its file)
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build/sub2"
python3 - "$ROOT" > "$ROOT/build/sub2/player_part.h" <<'P'
import glob,json,sys
r=sys.argv[1]; s=open(r+'/src/screens/player.c',encoding='utf-8').read()
a=s.index("/* the second language's tab:"); b=s.index('static void tray_data(void) {',a); sys.stdout.write(s[a:b])
a=s.index('/* the second language (screens/sub2.h): right above'); b=s.index('/* the subtitles */',a); sys.stdout.write(s[a:b])
for l in ('it','de','es','fr','pt','pt-BR'):
    d={}
    for f in [r+f'/assets/i18n/{l}.json']+glob.glob(r+f'/assets/i18n/{l}.*.json'): d.update(json.load(open(f,encoding='utf-8')))
    assert all(k in d for k in ('Second language','In the file','Languages','Off','None in this file','None found','Second subtitle language','Two languages at once, one above the other')),l
P
cc -std=gnu11 -D_GNU_SOURCE -Wall -Wextra -Wno-unused -Wno-unused-parameter -Wno-misleading-indentation -Wno-format-truncation -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} \
  -I"$ROOT/build/sub2" -I"$ROOT/src" -I"$ROOT/third_party/cjson" "$ROOT/tests/sub2/test_sub2.c" -lm -o "$ROOT/build/sub2/test"
"$ROOT/build/sub2/test"
