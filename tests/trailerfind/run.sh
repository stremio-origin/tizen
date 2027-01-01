#!/bin/bash
# tests/trailerfind/run.sh : a trailer looked for in the languages chosen (src/core/trailer.c), its network and clock played by the test
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build"
cc -std=c11 -D_GNU_SOURCE -Wall -Wextra -Werror -Wno-misleading-indentation -Wno-unused-parameter -Wno-format-truncation -Wno-missing-field-initializers -Wno-unused-function -Wno-sign-compare -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} \
  -I"$ROOT/tests/profiles/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" \
  "$ROOT/tests/trailerfind/test_trailerfind.c" "$ROOT/src/core/trlang.c" "$ROOT/third_party/cjson/cJSON.c" -lm -o "$ROOT/build/trailerfind_test"
"$ROOT/build/trailerfind_test" 2>"$ROOT/build/trailerfind.log" || { tail -40 "$ROOT/build/trailerfind.log"; exit 1; }
