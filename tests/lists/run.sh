#!/bin/bash
# tests/lists/run.sh [folder] : the person's own lists and everyone's, their rows on Home, and the card that fills them; the card as SVG into the folder
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build/lists" ${1:+"$1"}
python3 - "$ROOT" <<'P'
import glob,json,os,re,sys
r=sys.argv[1]; rd=lambda f: open(r+'/src/'+f,encoding='utf-8').read()
# the words the cards say, in every language that has them
q=lambda s: json.dumps(s,ensure_ascii=False); K=set(json.load(open(r+'/assets/i18n/it.lists.json',encoding='utf-8')))
for f in ['screens/listcard.c', 'ui/osk.c', 'core/lists.h']: K|=set(re.findall(r'\bT1?\("((?:[^"\\]|\\.)*)"',rd(f)))
K|=set(['Favorites'])
K=sorted(k.replace('\\xe2\\x80\\xa6','…') for k in K); L=['en']+sorted(os.path.basename(f)[:-len('.lists.json')] for f in glob.glob(r+'/assets/i18n/*.lists.json')); assert len(L)==7,L
o=['static const char *const KEYS[] = {'+','.join(map(q,K))+'};\nstatic const char *const LG[] = {'+','.join(map(q,L))+'};\nenum { NKEYS = %d, NLG = %d };\nstatic const char *const WORDS[][NKEYS] = {'%(len(K),len(L))]
for l in L:
    d={}
    if l!='en':
        for f in glob.glob(r+'/assets/i18n/'+l+'.json')+sorted(glob.glob(r+'/assets/i18n/'+l+'.*.json')): d.update(json.load(open(f,encoding='utf-8')))
        assert all(k in d for k in K),(l,[k for k in K if k not in d])
        assert all(set(re.findall(r'\{\w+\}',k))==set(re.findall(r'\{\w+\}',d[k])) for k in K),l
    o.append(' {'+','.join(q(d.get(k,k)) for k in K)+'},')
open(r+'/build/lists/words.h','w',encoding='utf-8').write('\n'.join(o)+'\n};\n')
P
W="-Wall -Wextra -Wno-unused -Wno-unused-parameter -Wno-misleading-indentation -Wno-format-truncation -Wno-missing-field-initializers -Wno-deprecated-declarations"
cc -std=gnu11 -D_GNU_SOURCE $W -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} -I"$ROOT/build/lists" -I"$ROOT/tests/profiles/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" -include "$ROOT/src/core/net.h" "$ROOT/tests/lists/test_logic.c" \
  "$ROOT/src/core/lists.c" "$ROOT/src/core/homeslots.c" "$ROOT/src/core/store.c" "$ROOT/third_party/cjson/cJSON.c" -lz -lm -lpthread -o "$ROOT/build/lists/logic"
cc -std=gnu11 -D_GNU_SOURCE $W -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} -I"$ROOT/build/lists" -I"$ROOT/tests/svg" -I"$ROOT/tests/svg/stub" -I"$ROOT/tests/profiles/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" "$ROOT/tests/lists/test_cards.c" "$ROOT/third_party/cjson/cJSON.c" -lm -o "$ROOT/build/lists/cards"
bad=0; "$ROOT/build/lists/logic" || bad=1; "$ROOT/build/lists/cards" "${1:-}" || bad=1; exit $bad
