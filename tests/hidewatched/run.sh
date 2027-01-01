#!/bin/bash
# tests/hidewatched/run.sh : "Hide what you have watched": what leaves a row, with the real store
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build/hidewatched"
W="-Wall -Wextra -Wno-unused -Wno-unused-parameter -Wno-misleading-indentation -Wno-format-truncation -Wno-missing-field-initializers -Wno-deprecated-declarations"
cc -std=gnu11 -D_GNU_SOURCE $W -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} -I"$ROOT/build/hidewatched" -I"$ROOT/tests/profiles/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" -include "$ROOT/src/core/net.h" "$ROOT/tests/hidewatched/test_logic.c" \
  "$ROOT/src/core/hidewatched.c" "$ROOT/src/core/store.c" "$ROOT/third_party/cjson/cJSON.c" -lz -lm -lpthread -o "$ROOT/build/hidewatched/logic"
"$ROOT/build/hidewatched/logic"
