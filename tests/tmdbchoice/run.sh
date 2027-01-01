#!/bin/bash
# tests/tmdbchoice/run.sh : "Translated titles" and "Translated posters" (src/core/tmdb.c), with TMDB's answers made up here
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build"; D="$(mktemp -d)"; trap 'rm -rf "$D"' EXIT
cc -std=c11 -D_GNU_SOURCE -Wall -Wextra -Wno-unused-parameter -Wno-misleading-indentation -Wno-format-truncation -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} \
  -I"$ROOT/tests/tmdbchoice/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" "$ROOT/tests/tmdbchoice/test_tmdbchoice.c" "$ROOT/src/core/tmdb.c" "$ROOT/third_party/cjson/cJSON.c" -lm -lpthread -o "$ROOT/build/tmdbchoice_test"
mkdir -p "$D/cache"; "$ROOT/build/tmdbchoice_test" "$D"
