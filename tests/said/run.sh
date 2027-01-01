#!/bin/bash
# tests/said/run.sh : "What did they say?", the subtitles it picks and how long they stay
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build/said"
cc -std=gnu11 -D_GNU_SOURCE -Wall -Wextra -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} -I"$ROOT/src" "$ROOT/tests/said/test_said.c" "$ROOT/src/core/said.c" -o "$ROOT/build/said/test"
"$ROOT/build/said/test"
