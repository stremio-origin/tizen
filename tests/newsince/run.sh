#!/bin/bash
# tests/newsince/run.sh : Home's row of what came out while away
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build"
cc -std=gnu11 -D_GNU_SOURCE -Wall -Wextra -Wno-unused -Wno-unused-parameter -Wno-misleading-indentation -Wno-format-truncation -O1 -g -no-pie ${SB_ASAN:+-fsanitize=address,undefined} -Wl,--unresolved-symbols=ignore-all \
  -I"$ROOT/tests/calendar/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" "$ROOT/tests/newsince/test_newsince.c" "$ROOT/src/core/countdown.c" "$ROOT/third_party/cjson/cJSON.c" -lm -o "$ROOT/build/newsince_test"
"$ROOT/build/newsince_test"
