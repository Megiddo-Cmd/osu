#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PARSER_BIN="$(mktemp "${TMPDIR:-/tmp}/osu-psp-parser.XXXXXX")"
INPUT_BIN="$(mktemp "${TMPDIR:-/tmp}/osu-psp-input.XXXXXX")"
MODE_BIN="$(mktemp "${TMPDIR:-/tmp}/osu-psp-mode.XXXXXX")"
trap 'rm -f "$PARSER_BIN" "$INPUT_BIN" "$MODE_BIN"' EXIT
cc -std=c99 -Wall -Wextra -Werror -pedantic -O2 \
  -o "$PARSER_BIN" "$ROOT/tests/test_beatmap.c" "$ROOT/src/beatmap.c"
"$PARSER_BIN" "$ROOT/assets/maps/Example.osu"
cc -std=c99 -Wall -Wextra -Werror -pedantic -O2 -I"$ROOT/tests" -I"$ROOT/tests/stubs" \
  -o "$INPUT_BIN" "$ROOT/tests/test_input.c" "$ROOT/src/psp_input.c"
"$INPUT_BIN"
cc -std=c99 -Wall -Wextra -Werror -pedantic -O2 \
  -o "$MODE_BIN" "$ROOT/tests/test_mode_input.c" "$ROOT/src/mode_input.c"
"$MODE_BIN"
