#!/bin/bash
# tests/pick/run.sh [folder] : "Pick for me", what it draws from, its card, and for two; the card as SVG into the folder
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build/pick" ${1:+"$1"}
python3 - "$ROOT" > "$ROOT/build/pick/words.h" <<'P'
import glob,json,os,sys
r=sys.argv[1]; q=lambda s: json.dumps(s,ensure_ascii=False); K=["Pick for me","Say how much time you have: out comes a title you haven’t seen.","Film or series","Either","Time you have","Length of an episode","No limit","Genre","Any genre","Find one","Another one","Looking for one…","Nothing for these choices. Try more time, or another genre.","Open","Change","Films","Series","Action","Comedy","Horror","Sci-Fi","Thriller","Drama","Animation","Adventure","Crime","Fantasy","Mystery","Family","Romance","War","Documentary","Who it is for","Just me","Me and {name}","Me and the main profile"]
L=['en']+sorted(os.path.basename(f)[:-len('.pick.json')] for f in glob.glob(r+'/assets/i18n/*.pick.json'))
print('static const char *const KEYS[] = {',','.join(map(q,K)),'};\nstatic const char *const LG[] = {',','.join(map(q,L)),'};\nenum { NKEYS = %d, NLG = %d };\nstatic const char *const WORDS[][NKEYS] = {'%(len(K),len(L)))
for l in L:
    d={}
    if l!='en':
        for f in glob.glob(r+'/assets/i18n/'+l+'.json')+sorted(glob.glob(r+'/assets/i18n/'+l+'.*.json')): d.update(json.load(open(f,encoding='utf-8')))
        assert all(k in d for k in K),(l,[k for k in K if k not in d])
    print(' {',','.join(q(d.get(k,k)) for k in K),'},')
print('};')
P
cc -std=gnu11 -D_GNU_SOURCE -Wall -Wextra -Wno-unused -Wno-unused-parameter -Wno-misleading-indentation -Wno-format-truncation -Wno-missing-field-initializers -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} \
  -I"$ROOT/build/pick" -I"$ROOT/tests/svg" -I"$ROOT/tests/svg/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" "$ROOT/tests/pick/test_pick.c" "$ROOT/third_party/cjson/cJSON.c" -lm -o "$ROOT/build/pick/test"
cc -std=gnu11 -D_GNU_SOURCE -Wall -Wextra -Wno-unused -Wno-unused-parameter -Wno-format-truncation -Wno-deprecated-declarations -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} \
  -I"$ROOT/tests/profiles/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" -include "$ROOT/src/core/net.h" "$ROOT/tests/pick/test_two.c" "$ROOT"/src/core/{twoseen,store}.c "$ROOT/third_party/cjson/cJSON.c" -lz -lm -lpthread -o "$ROOT/build/pick/two"
"$ROOT/build/pick/test" "$@"; "$ROOT/build/pick/two"
