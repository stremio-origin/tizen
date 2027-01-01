#!/bin/bash
# tests/topbar/run.sh [folder] : the top bar's tabs as words, icons and both, in every language; a page as SVG into the folder
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build/topbar" ${1:+"$1"}
python3 - "$ROOT" > "$ROOT/build/topbar/words.h" <<'P'
import glob,json,os,re,sys
r=sys.argv[1]; q=lambda s: json.dumps(s,ensure_ascii=False)
print('static const char *const LG[][4] = {')
for f in sorted(glob.glob(r+'/assets/i18n/*.json')):
    l=os.path.basename(f)[:-5]
    if '.' in l: continue
    d={}
    for g in [f]+sorted(glob.glob(r+'/assets/i18n/'+l+'.*.json')): d.update(json.load(open(g,encoding='utf-8')))
    print(' {',', '.join([q(l)]+[q(d.get(k,k)) for k in ('Discover','Home','Library')]),'},')
print('};\nstatic const struct { const char *name, *d; float sw; } IC[] = {')
for k,v in json.load(open(r+'/assets/icons.topbar.json',encoding='utf-8')).items():
    print(' {',q(k)+',',q(re.search(r' d="([^"]+)"',v)[1])+',',re.search(r'stroke-width="([^"]+)"',v)[1]+'f','},')
print('};')
P
cc -std=gnu11 -D_GNU_SOURCE -Wall -Wextra -Wno-unused -Wno-unused-parameter -Wno-misleading-indentation -Wno-format-truncation -Wno-missing-field-initializers -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} \
  -I"$ROOT/build/topbar" -I"$ROOT/tests/svg" -I"$ROOT/tests/svg/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" "$ROOT/tests/topbar/test_topbar.c" -lm -o "$ROOT/build/topbar/test"
"$ROOT/build/topbar/test" "$@"
