#!/bin/bash
# tests/calendar/run.sh [folder] : the countdown to an episode and the Calendar tab, in Italian; its pages as SVG into the folder
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build/calendar" ${1:+"$1"}
python3 - "$ROOT" > "$ROOT/build/calendar/words.h" <<'P'
import glob,json,sys
d={}
for f in sorted(glob.glob(sys.argv[1]+'/assets/i18n/it.*json')): d.update({k:v for k,v in json.load(open(f,encoding='utf-8')).items() if isinstance(v,str)})
print('static const char *const IT[][2] = {'); [print(' {',json.dumps(k,ensure_ascii=False),',',json.dumps(v,ensure_ascii=False),'},') for k,v in d.items()]; print('};')
P
cc -std=gnu11 -D_GNU_SOURCE -Wall -Wextra -Wno-unused -Wno-unused-parameter -Wno-misleading-indentation -Wno-format-truncation -Wno-missing-field-initializers -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} \
  -I"$ROOT/build/calendar" -I"$ROOT/tests/svg" -I"$ROOT/tests/svg/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" \
  "$ROOT/tests/calendar/test_calendar.c" "$ROOT/src/core/countdown.c" -lm -o "$ROOT/build/calendar/test"
cc -std=gnu11 -D_GNU_SOURCE -Wall -Wextra -Wno-unused -Wno-unused-parameter -Wno-misleading-indentation -Wno-format-truncation -Wno-missing-field-initializers -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} \
  -I"$ROOT/tests/calendar/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" "$ROOT/tests/calendar/test_dates.c" "$ROOT/src/core/countdown.c" "$ROOT/third_party/cjson/cJSON.c" -lm -o "$ROOT/build/calendar/dates"
ASAN_OPTIONS=detect_leaks=0 "$ROOT/build/calendar/dates"
"$ROOT/build/calendar/test" "$@"
