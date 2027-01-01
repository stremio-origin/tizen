#!/bin/bash
# tests/catpick/run.sh [folder] : the page Discover's catalogs are picked from, by the remote's keys; its pages as SVG into the folder
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build" ${1:+"$1"}
cc -std=c11 -D_GNU_SOURCE -Wall -Wextra -Wno-unused-parameter -Wno-unused-function -Wno-misleading-indentation -Wno-format-truncation -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} -I"$ROOT/tests/svg" -I"$ROOT/tests/svg/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" \
  "$ROOT/tests/catpick/test_catpick.c" "$ROOT/src/screens/catpick.c" "$ROOT/src/ui/picklist.c" -lm -o "$ROOT/build/catpick_test"
"$ROOT/build/catpick_test" "$@"
