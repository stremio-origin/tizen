#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/../.."
mkdir -p build
cc -std=c11 -Wall -Wextra -Werror -Wno-deprecated-declarations -g ${SB_ASAN:+-fsanitize=address,undefined} \
  -Isrc -Ithird_party/cjson tests/tizenpreview/test_preview.c src/platform/tizen/preview.c \
  src/platform/tizen/title_request.c third_party/cjson/cJSON.c -lm -lpthread -o build/tizen_preview_test
build/tizen_preview_test
