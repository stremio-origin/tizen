#!/bin/bash
# tests/kids/exit.sh : the ways out of a Kids profile, and whose code they ask
# (the page's file whole, what this part of it never calls left out at link time)
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build"
cc -std=gnu11 -D_GNU_SOURCE -Wall -Wextra -Wno-unused -Wno-unused-parameter -Wno-misleading-indentation -Wno-format-truncation -O1 -g -no-pie ${SB_ASAN:+-fsanitize=address,undefined} -Wl,--unresolved-symbols=ignore-all \
  -I"$ROOT/tests/svg" -I"$ROOT/tests/svg/stub" -I"$ROOT/tests/profiles/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" "$ROOT/tests/kids/test_exit.c" -lm -o "$ROOT/build/kids_exit_test"
"$ROOT/build/kids_exit_test"
