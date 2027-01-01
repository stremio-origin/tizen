#!/bin/bash
# tests/trailerzoom/run.sh : Home's trailer full screen and back (src/core/trzoom.c), and what keeps it playing (src/core/bgtrailer.c), its clock played by the test
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build"
cc -std=c11 -D_GNU_SOURCE -Wall -Wextra -Werror -Wno-unused-parameter -Wno-misleading-indentation -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} \
  -I"$ROOT/src" -I"$ROOT/third_party/cjson" "$ROOT/tests/trailerzoom/test_trailerzoom.c" "$ROOT/src/core/trzoom.c" "$ROOT/third_party/cjson/cJSON.c" -lm -o "$ROOT/build/trailerzoom_test"
"$ROOT/build/trailerzoom_test" 2>"$ROOT/build/trailerzoom.log" || { tail -40 "$ROOT/build/trailerzoom.log"; exit 1; }
