#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BIN="$(mktemp "${TMPDIR:-/tmp}/osu-psp-test.XXXXXX")"
trap 'rm -f "$BIN"' EXIT
cc -std=c99 -Wall -Wextra -Werror -pedantic -O2 \
  -o "$BIN" "$ROOT/tests/test_beatmap.c" "$ROOT/src/beatmap.c"
"$BIN" "$ROOT/assets/maps/Example.osu"
