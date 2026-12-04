#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
cc -std=c99 -O2 -Wall -Wextra -pedantic -Isrc \
  tests/test_native_rules.c src/beatmap.c src/osu_rules.c src/mode_input.c \
  -lm -o tests/TEST_NATIVE_RULES
trap 'rm -f tests/TEST_NATIVE_RULES' EXIT
./tests/TEST_NATIVE_RULES
