#!/bin/bash
# Subtitles out of the way of the controls, and a held click as a held OK, on the app's own code: tests/subsrise/run.sh
# SB_SRC=<another checkout's src> tests that one instead.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; T="$ROOT/tests/subsrise"; SRC="${SB_SRC:-$ROOT/src}"; B="$ROOT/build/subsrise"; mkdir -p "$B"
python3 - "$SRC" > "$B/part.h" <<'P'
import re,sys
rd=lambda f: open(sys.argv[1]+'/'+f,encoding='utf-8').read()
def cut(s,a,b): i=s.index(a); return s[i:s.index(b,i)]
p=rd('screens/player.c'); a=rd('core/app.c'); w=rd('screens/whos.c'); m=rd('screens/streams.c')
# the height given to the styled lines, as the player hands it over
if 'static double ass_line(' in p: print(cut(p,'static double ass_line(','static void ass_sync(void) {'))
print('static double line_of(float vy, float vh) { (void)vy; (void)vh; return %s; }' % re.search(r'asssubs_set_line\((.*)\);',p)[1])
# the picture subtitles' own drawing loop
d=cut(p,'static void pics_draw(void) {','static void draw_subs_lines(void) {'); i=d.index('ox = vx; oy = vy; }')+len('ox = vx; oy = vy; }'); d=d[i:d.index('subDrew = 1; }')]
print('static void pics_loop(const PicFrame *f, float kx, float ky, float ox, float oy) {'+d+'}')
print(cut(a,'void app_pointer_button(int down, float x, float y) {','/* the wheel = the Up/Down arrows'))
# what a click on a face and on a source is given
for n,s,c in (('face',w,r'hit_add\(cx - FD / 2, ROWY - FD / 2, FD, FD \+ 90, hit_tile, (\w+), i, 0\)'),('source',m,r'hit_add\(x0, iy, LW, ih, item_focus, (\w+), i, 0\)')):
    print('#define %s_ACT %s' % (n.upper(), 'NULL' if re.search(c,s)[1]=='NULL' else 'own_act'))
P
cc -std=gnu11 -Wall -Wno-misleading-indentation -Wno-unused-function -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} -I"$B" "$T/test_subsrise.c" -lm -o "$B/test"
"$B/test"
