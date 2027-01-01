#!/bin/bash
# tests/pick/real.sh : "Pick for me" on Cinemeta's own catalogs as they are today, read with the app's own functions: what was asked for is what comes out, and enough of it
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; O="$ROOT/build/pickreal"; mkdir -p "$O"; export O
for t in movie series; do for k in top imdbRating; do for g in Action Comedy Horror Drama Animation; do for s in 0 50 100 150 200 250; do echo "$t $k $g $s"; done; done; done; done |
  xargs -P 8 -L 1 bash -c 'curl -fsSL -m 20 --retry 1 "https://v3-cinemeta.strem.io/catalog/$0/$1/skip=$3&genre=$2.json" -o "$O/$0_$1_$2_$3.json" || true'
n=$(ls "$O" | grep -c json || true); echo "$n pages of 120"; if [ "$n" -lt 100 ]; then echo "::warning::Cinemeta did not answer: not tried on its real catalogs"; exit 0; fi
python3 - "$ROOT" "$O" <<'P'
import re,sys
r,o=sys.argv[1:]; s=open(r+'/src/core/stremio.c',encoding='utf-8').read(); out=[]
for a in ('static void copy_str(','void sb_meta_line(','void sb_fill_item(','static ItemList *list_from_metas(','static int unit_at(','int sb_runtime_min('):
    i=s.index('\n'+a)+1; d=0; j=i
    while True:
        d+={'{':1,'}':-1}.get(s[j],0); j+=1
        if s[j-1]=='}' and not d: break
    out.append(s[i:j])
open(o+'/real.h','w',encoding='utf-8').write('\n'.join(out)+'\n')
P
cc -std=gnu11 -D_GNU_SOURCE -Wall -Wextra -Wno-unused -Wno-unused-parameter -Wno-misleading-indentation -Wno-format-truncation -Wno-missing-field-initializers -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} \
  -I"$O" -I"$ROOT/src" -I"$ROOT/third_party/cjson" "$ROOT/tests/pick/test_real.c" "$ROOT/third_party/cjson/cJSON.c" -lm -o "$O/test"
"$O/test" "$O"
