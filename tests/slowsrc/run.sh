#!/bin/bash
# tests/slowsrc/run.sh [folder] : another source offered when one keeps stopping, when it is and its card; the card as SVG
# into the folder
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build/slowsrc" ${1:+"$1"}
python3 - "$ROOT" > "$ROOT/build/slowsrc/words.h" <<'P'
import glob,json,os,re,sys
r=sys.argv[1]; q=lambda s: json.dumps(s,ensure_ascii=False); K=sorted(set(json.load(open(r+'/assets/i18n/it.slowsrc.json',encoding='utf-8')))|set(re.findall(r'\bT\("((?:[^"\\]|\\.)*)"',open(r+'/src/screens/slowcard.c',encoding='utf-8').read())))
L=['en']+sorted(os.path.basename(f)[:-len('.slowsrc.json')] for f in glob.glob(r+'/assets/i18n/*.slowsrc.json')); assert len(L)==7,L
print('static const char *const KEYS[] = {',','.join(map(q,K)),'};\nstatic const char *const LG[] = {',','.join(map(q,L)),'};\nenum { NKEYS = %d, NLG = %d };\nstatic const char *const WORDS[][NKEYS] = {'%(len(K),len(L)))
for l in L:
    d={}
    if l!='en':
        for f in glob.glob(r+'/assets/i18n/'+l+'.json')+sorted(glob.glob(r+'/assets/i18n/'+l+'.*.json')): d.update(json.load(open(f,encoding='utf-8')))
        assert all(k in d for k in K),(l,[k for k in K if k not in d])
    print(' {',','.join(q(d.get(k,k)) for k in K),'},')
print('};')
P
W="-Wall -Wextra -Wno-unused -Wno-unused-parameter -Wno-misleading-indentation -Wno-format-truncation -Wno-missing-field-initializers"
cc -std=gnu11 -D_GNU_SOURCE $W -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} -I"$ROOT/src" "$ROOT/tests/slowsrc/test_logic.c" "$ROOT/src/core/slowsrc.c" -o "$ROOT/build/slowsrc/logic"
cc -std=gnu11 -D_GNU_SOURCE $W -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} -I"$ROOT/build/slowsrc" -I"$ROOT/tests/svg" -I"$ROOT/tests/svg/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" "$ROOT/tests/slowsrc/test_card.c" -lm -o "$ROOT/build/slowsrc/card"
"$ROOT/build/slowsrc/logic"; "$ROOT/build/slowsrc/card" "$@"
