#!/bin/bash
# tests/kids/run.sh : a Kids profile's choices (src/core/kids.c)
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build"
cc -std=c11 -D_GNU_SOURCE -Wall -Wextra -Werror -Wno-unused-parameter -Wno-misleading-indentation -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} \
  -I"$ROOT/src" -I"$ROOT/third_party/cjson" \
  "$ROOT/tests/kids/test_kids.c" "$ROOT/src/core/kids.c" "$ROOT/third_party/cjson/cJSON.c" -lm -o "$ROOT/build/kids_test"
"$ROOT/build/kids_test"
