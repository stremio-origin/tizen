#!/bin/bash
# tests/phonetype/run.sh [folder] : typing from the phone beside a letter board: what arrives and how it looks; as SVG into the folder
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build/phonetype" ${1:+"$1"}
python3 - "$ROOT" <<'P'
import glob,json,os,re,sys
r=sys.argv[1]; rd=lambda f: open(r+'/src/'+f,encoding='utf-8').read()
# the words the cards say, in every language that has them
q=lambda s: json.dumps(s,ensure_ascii=False); K=set(json.load(open(r+'/assets/i18n/it.phonetype.json',encoding='utf-8')))
for f in ['ui/phonetype.c']: K|=set(re.findall(r'\bT1?\("((?:[^"\\]|\\.)*)"',rd(f)))
K=sorted(k.replace('\\xe2\\x80\\xa6','…') for k in K); L=['en']+sorted(os.path.basename(f)[:-len('.phonetype.json')] for f in glob.glob(r+'/assets/i18n/*.phonetype.json')); assert len(L)==7,L
o=['static const char *const KEYS[] = {'+','.join(map(q,K))+'};\nstatic const char *const LG[] = {'+','.join(map(q,L))+'};\nenum { NKEYS = %d, NLG = %d };\nstatic const char *const WORDS[][NKEYS] = {'%(len(K),len(L))]
for l in L:
    d={}
    if l!='en':
        for f in glob.glob(r+'/assets/i18n/'+l+'.json')+sorted(glob.glob(r+'/assets/i18n/'+l+'.*.json')): d.update(json.load(open(f,encoding='utf-8')))
        assert all(k in d for k in K),(l,[k for k in K if k not in d])
        assert all(set(re.findall(r'\{\w+\}',k))==set(re.findall(r'\{\w+\}',d[k])) for k in K),l
    o.append(' {'+','.join(q(d.get(k,k)) for k in K)+'},')
open(r+'/build/phonetype/words.h','w',encoding='utf-8').write('\n'.join(o)+'\n};\n')
P
W="-Wall -Wextra -Wno-unused -Wno-unused-parameter -Wno-misleading-indentation -Wno-format-truncation -Wno-missing-field-initializers -Wno-deprecated-declarations"
cc -std=gnu11 -D_GNU_SOURCE $W -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} -I"$ROOT/build/phonetype" -I"$ROOT/tests/svg" -I"$ROOT/tests/svg/stub" -I"$ROOT/tests/profiles/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" "$ROOT/tests/phonetype/test_cards.c" "$ROOT/third_party/cjson/cJSON.c" -lm -o "$ROOT/build/phonetype/cards"
"$ROOT/build/phonetype/cards" "${1:-}"
