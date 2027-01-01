#!/bin/bash
# tests/folders/run.sh [folder] : Discover's folders, made from catalogs and from an addon's collections, by the remote's keys; their pages as SVG into the folder
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build/folders" ${1:+"$1"}
python3 - "$ROOT" <<'P'
import glob,json,sys
r=sys.argv[1]; d={}
for f in [r+'/assets/i18n/it.json']+sorted(glob.glob(r+'/assets/i18n/it.*.json')): d.update({k:v for k,v in json.load(open(f,encoding='utf-8')).items() if isinstance(v,str)})
with open(r+'/build/folders/words.h','w',encoding='utf-8') as o:
    o.write('static const char *const IT[][2] = {\n'+''.join(' { %s, %s },\n'%(json.dumps(k,ensure_ascii=False),json.dumps(v,ensure_ascii=False)) for k,v in d.items())+'};\n')
# the app's own way from a catalog's places to its address, taken as it is
s=open(r+'/src/core/stremio.c',encoding='utf-8').read(); out=[]
for a in ('static void copy_str(','static void def_url(','static void def_q(','static void def_set(','static int disc_cat_ok(','int sb_disc_cat_ok(','static const cJSON *disc_cat_of(','void sb_disc_with_genre(','int sb_disc_def_at('):
    i=s.index('\n'+a)+1; depth=0; j=i
    while True:
        depth+={'{':1,'}':-1}.get(s[j],0); j+=1
        if s[j-1]=='}' and not depth: break
    out.append(s[i:j])
open(r+'/build/folders/real.h','w',encoding='utf-8').write('\n'.join(out)+'\n')
P
cc -std=gnu11 -D_GNU_SOURCE -Wall -Wextra -Wno-unused -Wno-unused-parameter -Wno-misleading-indentation -Wno-format-truncation -Wno-missing-field-initializers -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} \
  -I"$ROOT/build/folders" -I"$ROOT/tests/svg" -I"$ROOT/tests/svg/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" "$ROOT/tests/folders/test_folders.c" "$ROOT/src/core/folders.c" "$ROOT/src/core/addons.c" "$ROOT/third_party/cjson/cJSON.c" -lm -o "$ROOT/build/folders/test"
"$ROOT/build/folders/test" "$@"
