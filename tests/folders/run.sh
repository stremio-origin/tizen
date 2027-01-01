#!/bin/bash
# tests/folders/run.sh [folder] : Discover's folders, made from catalogs and from an addon's collections, by the remote's keys; their pages as SVG into the folder
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build/folders" ${1:+"$1"}
python3 - "$ROOT" <<'P'
import glob,json,re,sys
r=sys.argv[1]; d={}
for f in [r+'/assets/i18n/it.json']+sorted(glob.glob(r+'/assets/i18n/it.*.json')): d.update({k:v for k,v in json.load(open(f,encoding='utf-8')).items() if isinstance(v,str)})
with open(r+'/build/folders/words.h','w',encoding='utf-8') as o:
    o.write('static const char *const IT[][2] = {\n'+''.join(' { %s, %s },\n'%(json.dumps(k,ensure_ascii=False),json.dumps(v,ensure_ascii=False)) for k,v in d.items())+'};\n')
with open(r+'/build/folders/icons.h','w',encoding='utf-8') as o: # the logos' own paths, for the pages
    o.write('static const struct { const char *name, *d; int vb; } IC[] = {\n'+''.join(' { "%s", "%s", %s },\n'%(k,re.search(r' d="([^"]+)"',v)[1],re.search(r'viewBox="0 0 (\d+)',v)[1]) for k,v in json.load(open(r+'/assets/icons.plats.json',encoding='utf-8')).items())+'};\n')
# every choice of Appearance can be reached: its page is not shown where Home Studio is, so each has a stop there
st=open(r+'/src/screens/settings.c',encoding='utf-8').read(); bo=open(r+'/src/screens/board.c',encoding='utf-8').read()
look=re.findall(r'\{ "(\w+)", \w+, \d+, "',st[st.index('} LOOK[] = '):].split(';')[0]); cat=re.findall(r'"(\w+)"',re.search(r'CAT_KEY\[NCATS\] = \{([^}]*)\}',bo)[1])
lost=[k for k in look if k not in cat and k not in ('bgTrailer','bgTrailerVol')] # (those two: on the Trailers stop, under its place)
assert len(look)>=8 and not lost,'no way to these settings on the TV: %s (of %s)'%(lost,look)
print(len(look),'choices of Appearance, all in Home Studio')
ni=re.search(r'enum \{ (C_LAYOUT[^}]*), NCATS \}',bo)[1].count(',')+1; assert all(len(re.findall(r'"[^"]*"|NULL',re.search(r'%s\[NCATS\] = \{([^}]*)\}'%a,bo)[1]))==ni for a in ('CAT_NAME','CAT_ICON','CAT_KEY')),'the studio\'s stops'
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
# the logos as the app fills them (nothing of the screen is asked of it here)
cc -std=gnu11 -D_GNU_SOURCE -Wall -Wextra -Wno-unused -Wno-unused-parameter -Wno-misleading-indentation -Wno-format-truncation -Wno-missing-field-initializers -O2 -g ${SB_ASAN:+-fsanitize=address,undefined} -no-pie -Wl,--unresolved-symbols=ignore-all \
  -I"$ROOT/tests/svg/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" "$ROOT/tests/folders/test_logos.c" "$ROOT/third_party/cjson/cJSON.c" -lm -o "$ROOT/build/folders/logos"
"$ROOT/build/folders/logos" "$ROOT/assets"
