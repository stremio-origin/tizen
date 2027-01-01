#!/bin/bash
# tests/backup/run.sh : a profile's copy: what goes in it and how it is put back, and the phone's page that keeps it
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; mkdir -p "$ROOT/build"
W="-Wall -Wextra -Wno-unused -Wno-unused-parameter -Wno-misleading-indentation -Wno-format-truncation -Wno-missing-field-initializers -Wno-deprecated-declarations"
cc -std=gnu11 -D_GNU_SOURCE $W -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} -I"$ROOT/tests/profiles/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" -include "$ROOT/src/core/net.h" "$ROOT/tests/backup/test_copy.c" \
  "$ROOT"/src/core/{backup,store}.c "$ROOT/third_party/cjson/cJSON.c" -lz -lm -lpthread -o "$ROOT/build/backup_copy_test"
cc -std=c11 -D_GNU_SOURCE -Wall -Wextra -Wno-unused-parameter -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} -I"$ROOT/tests/profiles/stub" -I"$ROOT/src" -I"$ROOT/third_party/cjson" \
  "$ROOT/tests/backup/test_page.c" "$ROOT/src/core/httpd.c" -lpthread -lm -o "$ROOT/build/backup_page_test"
"$ROOT/build/backup_copy_test"; SB_PHONE_TOKEN=0123456789abcdef "$ROOT/build/backup_page_test" "$ROOT/build/backuppage.html"
