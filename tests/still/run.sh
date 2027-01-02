#!/bin/bash
# tests/still/run.sh [folder] : "Are you still watching?", when it asks and its card; the card as SVG into the folder
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build/still" ${1:+"$1"}
python3 - "$ROOT" > "$ROOT/build/still/words.h" <<'P'
import glob,json,os,sys
r=sys.argv[1]; q=lambda s: json.dumps(s,ensure_ascii=False); K=["Are you still watching?","Continue","Stop here"]
L=['en']+sorted(os.path.basename(f)[:-len('.still.json')] for f in glob.glob(r+'/assets/i18n/*.still.json'))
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
  -I"$ROOT/build/still" -I"$ROOT/tests/svg" -I"$ROOT/tests/svg/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" "$ROOT/tests/still/test_still.c" -lm -o "$ROOT/build/still/test"
"$ROOT/build/still/test" "$@"
