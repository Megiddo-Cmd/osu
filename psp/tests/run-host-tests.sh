#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmpdir=$(mktemp -d)
trap 'rm -rf "$tmpdir"' EXIT HUP INT TERM

cc -std=c99 -O2 -Wall -Wextra -Werror -pedantic -Isrc \
  tests/test_native_rules.c src/beatmap.c src/osu_rules.c src/mode_input.c \
  -lm -o "$tmpdir/test_native_rules"
"$tmpdir/test_native_rules"

for mode in mania taiko catch; do
  cc -std=c99 -O2 -Wall -Wextra -Werror -pedantic -Isrc \
    "tests/test_${mode}_port.c" "src/${mode}_port.c" -lm \
    -o "$tmpdir/test_${mode}_port"
  "$tmpdir/test_${mode}_port"
done
