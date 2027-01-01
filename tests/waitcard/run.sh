#!/bin/bash
# tests/waitcard/run.sh : a film waited for can be watched: when the card comes, what its answers do, its words in every language
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; B="$ROOT/build/waitcard"; mkdir -p "$B/GLES2"
echo 'typedef unsigned GLuint; typedef int GLint; typedef unsigned GLenum; typedef float GLfloat; typedef int GLsizei;' > "$B/GLES2/gl2.h"
python3 - "$ROOT" > "$B/words.h" <<'P'
import glob,json,re,sys
r=sys.argv[1]; K=sorted(set(re.findall(r'"((?:Now|There|Watch now|Later)[^"]*)"',open(r+'/src/screens/waitcard.c',encoding='utf-8').read()))); assert len(K)==4,K
L=['en','it','de','es','fr','pt','pt-BR']; q=lambda s: json.dumps(s,ensure_ascii=False)
print('static const char *const KEYS[] = {',','.join(map(q,K)),'}, *const LG[] = {',','.join(map(q,L)),'};\nenum { NKEYS = %d, NLG = %d };\nstatic const char *const WORDS[][NKEYS] = {'%(len(K),len(L)))
for l in L:
    d={}
    for f in [] if l=='en' else glob.glob(r+'/assets/i18n/'+l+'.json')+sorted(glob.glob(r+'/assets/i18n/'+l+'.*.json')): d.update(json.load(open(f,encoding='utf-8')))
    assert l=='en' or all(k in d for k in K),(l,[k for k in K if k not in d]); print(' {',','.join(q(d.get(k,k)) for k in K),'},')
print('};')
P
cc -std=gnu11 -D_GNU_SOURCE -Wall -Wextra -Wno-unused -Wno-unused-parameter -Wno-misleading-indentation -Wno-format-truncation -Wno-missing-field-initializers -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} -I"$B" -I"$ROOT/tests/profiles/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" "$ROOT/tests/waitcard/test_waitcard.c" -lm -o "$B/test"
"$B/test"
