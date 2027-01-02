#!/bin/bash
# tests/tmdbprofiles/run.sh : the TMDB key for every profile or only for some (src/core/tmdb.c)
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build"; D="$(mktemp -d)"; trap 'rm -rf "$D"' EXIT
cc -std=c11 -D_GNU_SOURCE -Wall -Wextra -Wno-unused-parameter -Wno-misleading-indentation -Wno-format-truncation -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} \
  -I"$ROOT/tests/tmdbprofiles/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" "$ROOT/tests/tmdbprofiles/test_tmdbprofiles.c" "$ROOT/src/core/tmdb.c" "$ROOT/third_party/cjson/cJSON.c" -lm -lpthread -o "$ROOT/build/tmdbprofiles_test"
mkdir -p "$D/cache"; "$ROOT/build/tmdbprofiles_test" "$D"
