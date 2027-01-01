#!/bin/bash
# tests/srcfilters/run.sh [folder] : clean sources and the filters over the list, what they decide and how the row looks;
# the row as SVG into the folder
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build/srcfilters" ${1:+"$1"}
python3 - "$ROOT" <<'P'
import glob,json,os,sys
r=sys.argv[1]; q=lambda s: json.dumps(s,ensure_ascii=False); K=sorted(json.load(open(r+'/assets/i18n/it.srcfilters.json',encoding='utf-8')))
L=['en']+sorted(os.path.basename(f)[:-len('.srcfilters.json')] for f in glob.glob(r+'/assets/i18n/*.srcfilters.json')); assert len(L)==7,L
o=['static const char *const KEYS[] = {'+','.join(map(q,K))+'};\nstatic const char *const LG[] = {'+','.join(map(q,L))+'};\nenum { NKEYS = %d, NLG = %d };\nstatic const char *const WORDS[][NKEYS] = {'%(len(K),len(L))]
for l in L:
    d=json.load(open(r+'/assets/i18n/'+l+'.srcfilters.json',encoding='utf-8')) if l!='en' else {k:k for k in K}; assert set(d)==set(K),l
    assert all(('{n}' in k)==('{n}' in d[k]) for k in K),l
    o.append(' {'+','.join(q(d[k]) for k in K)+'},')
open(r+'/build/srcfilters/words.h','w',encoding='utf-8').write('\n'.join(o)+'\n};\n')
# the filters' row, as src/screens/streams.c has it
s=open(r+'/src/screens/streams.c',encoding='utf-8').read(); a=s.index("/* the filters' row:"); b=s.index('static void filt_turn('); c=s.index('static void draw_filters('); d=s.index('\n  gfx_clip_pop(); }\n',c)+len('\n  gfx_clip_pop(); }\n')
open(r+'/build/srcfilters/filters.h','w',encoding='utf-8').write(s[a:b]+s[c:d])
P
W="-Wall -Wextra -Wno-unused -Wno-unused-parameter -Wno-misleading-indentation -Wno-format-truncation -Wno-missing-field-initializers -Wno-deprecated-declarations"
cc -std=gnu11 -D_GNU_SOURCE -DSB_BEST_PURE $W -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} -I"$ROOT/tests/profiles/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" -include "$ROOT/src/core/net.h" "$ROOT/tests/srcfilters/test_logic.c" \
  "$ROOT"/src/core/{srcfilter,srcsift,best,store}.c "$ROOT/third_party/cjson/cJSON.c" -lz -lm -lpthread -o "$ROOT/build/srcfilters/logic"
cc -std=gnu11 -D_GNU_SOURCE $W -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} -I"$ROOT/build/srcfilters" -I"$ROOT/tests/svg" -I"$ROOT/tests/svg/stub" -I"$ROOT/tests/profiles/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" "$ROOT/tests/srcfilters/test_row.c" "$ROOT/third_party/cjson/cJSON.c" -lm -o "$ROOT/build/srcfilters/row"
bad=0; "$ROOT/build/srcfilters/logic" || bad=1; "$ROOT/build/srcfilters/row" "${1:-}" || bad=1; exit $bad
