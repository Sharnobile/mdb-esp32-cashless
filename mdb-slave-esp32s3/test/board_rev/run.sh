#!/usr/bin/env sh
# Host test for main/board_rev.h — no board needed, pure decoding.
#
#   ./run.sh
set -e
DIR=$(cd "$(dirname "$0")" && pwd)
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT

cc -std=c11 -Wall -Wextra \
   -I "$DIR/../../main" \
   -o "$OUT/test_board_rev" "$DIR/test_board_rev.c" -lm

"$OUT/test_board_rev"
