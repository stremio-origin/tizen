#!/bin/bash
# Films with more subtitle tracks than the lists used to hold: tests/manysubs/run.sh   (needs ffmpeg; mkvmerge too, when there)
# SB_SRC=<another checkout's src> tests that one instead.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; T="$ROOT/tests/manysubs"; SRC="${SB_SRC:-$ROOT/src}"; B="$ROOT/build/manysubs"; mkdir -p "$B"
python3 "$T/make.py" "$B/films"
# the player's own list, out of screens/player.c: its size, its arrays and load_emb_tracks as they are
PL="$SRC/screens/player.c"
{ grep -E '^#define EMB_MAX' "$PL" || true
  echo "static struct { $(grep -oE 'VidTrack emb\[[A-Z_0-9]+\];' "$PL" | head -1) int nEmb, embKnown, mkvTracksOk, autoSubDone; } P;"
  grep -E '^static (int embKind|char embTag)\[|^static const char \*sub_codec_tag' "$PL"
  awk '/^static void load_emb_tracks\(void\) \{/ { on = 1 } on { print } on && /^\}/ { exit }' "$PL"; } > "$B/player_part.h"
cc -std=c11 -D_GNU_SOURCE -Wall -Wextra -Wno-unused-parameter -Wno-misleading-indentation -Wno-format-truncation -Wno-dangling-else -O1 -g ${SB_ASAN:+-fsanitize=address,undefined} \
  -I"$T/stub" -I"$B" -I"$SRC" "$T/test_manysubs.c" "$SRC/core/mkvsubs.c" -lz -lpthread -lm -o "$B/test"
r=0; for f in grouped single; do [ -f "$B/films/$f.mkv" ] || continue; echo "== $f.mkv"; "$B/test" "$B/films/$f.mkv" "$B/films/tracks.txt" 2>"$B/$f.log" || r=1; done; exit $r
