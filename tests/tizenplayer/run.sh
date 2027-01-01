#!/bin/bash
# Pause, jumps and resume on a Samsung: the app's player layer over a player that behaves as a TV's: tests/tizenplayer/run.sh
# SB_SRC=<another checkout's src> tests that one instead.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; T="$ROOT/tests/tizenplayer"; SRC="${SB_SRC:-$ROOT/src}"; B="$ROOT/build/tizenplayer"; mkdir -p "$B"
cc -std=gnu11 -D_GNU_SOURCE -Wall -Wno-misleading-indentation -Wno-format-truncation -Wno-unused-function -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} \
  -I"$T/stub" -I"$SRC" "$T/test_player.c" -lpthread -lm -ldl -o "$B/test"
r=0; for n in pause again refused stale busy burst lookup tracks; do timeout 30 "$B/test" $n 2>"$B/$n.log" || { r=1; echo "$n: FAILED"; tail -12 "$B/$n.log" | cut -c1-300; }; done; exit $r
