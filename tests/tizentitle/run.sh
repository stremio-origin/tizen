#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/../.."
mkdir -p build
cc -std=c11 -Wall -Wextra -Werror -Wno-deprecated-declarations -g ${SB_ASAN:+-fsanitize=address,undefined} \
  -Isrc -Ithird_party/cjson tests/tizentitle/test_title.c src/platform/tizen/title_request.c \
  third_party/cjson/cJSON.c -lm -lpthread -o build/tizen_title_test
build/tizen_title_test
