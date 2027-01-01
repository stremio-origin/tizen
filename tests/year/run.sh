#!/bin/bash
# tests/year/run.sh [folder] : this profile's year, what is kept of it and its card; the card as SVG into the folder
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build/year" ${1:+"$1"}
python3 - "$ROOT" > "$ROOT/build/year/words.h" <<'P'
import glob,json,os,re,sys
r=sys.argv[1]; q=lambda s: json.dumps(s,ensure_ascii=False); K=set(json.load(open(r+'/assets/i18n/it.year.json',encoding='utf-8')))
dec=lambda s: re.sub(r'(?:\\x[0-9a-f]{2})+',lambda m: bytes.fromhex(m[0].replace('\\x','')).decode(),s)
for f in ['screens/yearcard.c']:
    K|={dec(k) for k in re.findall(r'\bT1?\("((?:[^"\\]|\\.)*)"',open(r+'/src/'+f,encoding='utf-8').read())}
K=sorted(K|{"Drama","Comedy","Animation","Adventure"})
L=['en']+sorted(os.path.basename(f)[:-len('.year.json')] for f in glob.glob(r+'/assets/i18n/*.year.json'))
print('static const char *const KEYS[] = {',','.join(map(q,K)),'};\nstatic const char *const LG[] = {',','.join(map(q,L)),'};\nenum { NKEYS = %d, NLG = %d };\nstatic const char *const WORDS[][NKEYS] = {'%(len(K),len(L)))
for l in L:
    d={}
    if l!='en':
        for f in glob.glob(r+'/assets/i18n/'+l+'.json')+sorted(glob.glob(r+'/assets/i18n/'+l+'.*.json')): d.update(json.load(open(f,encoding='utf-8')))
        assert all(k in d for k in K),(l,[k for k in K if k not in d])
        assert all(set(re.findall(r'\{\w+\}',k))==set(re.findall(r'\{\w+\}',d[k])) for k in K),l
    print(' {',','.join(q(d.get(k,k)) for k in K),'},')
print('};')
P
W="-Wall -Wextra -Wno-unused -Wno-unused-parameter -Wno-misleading-indentation -Wno-format-truncation -Wno-missing-field-initializers -Wno-deprecated-declarations"
cc -std=gnu11 -D_GNU_SOURCE $W -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} -I"$ROOT/tests/profiles/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" -include "$ROOT/src/core/net.h" "$ROOT/tests/year/test_logic.c" \
  "$ROOT"/src/core/{yearlog,store}.c "$ROOT/third_party/cjson/cJSON.c" -lz -lm -lpthread -o "$ROOT/build/year/logic" &
cc -std=gnu11 -D_GNU_SOURCE $W -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} -I"$ROOT/build/year" -I"$ROOT/tests/svg" -I"$ROOT/tests/svg/stub" -I"$ROOT/tests/profiles/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" "$ROOT/tests/year/test_cards.c" -lm -o "$ROOT/build/year/cards"
wait $!
"$ROOT/build/year/logic"; "$ROOT/build/year/cards" "${1:-}"
