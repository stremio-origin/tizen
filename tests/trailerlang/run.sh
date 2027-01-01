#!/bin/bash
# tests/trailerlang/run.sh : a trailer's language (src/core/trlang.c): the choices in order, the page's trailer, the playlist made for the TV
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build"
cc -std=c11 -D_GNU_SOURCE -Wall -Wextra -Werror -Wno-misleading-indentation -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} -I"$ROOT/src" \
  "$ROOT/tests/trailerlang/test_trailerlang.c" "$ROOT/src/core/trlang.c" -o "$ROOT/build/trailerlang_test"
"$ROOT/build/trailerlang_test"
