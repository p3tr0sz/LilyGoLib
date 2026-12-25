#!/usr/bin/env bash
# Build and run the host test of the "Display speed" setting (examples/factory/display_speed.cpp).
#
# The setting is plain C++ apart from its config file and the log, which the test fakes
# (tools/display_speed_host_test.cpp). Compiled with the address and UB sanitizers. Run from anywhere.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
# A folder of its own: another checkout may run its tests at the same time.
BUILD="$(mktemp -d "${TMPDIR:-/tmp}/display_speed_host_test.XXXXXX")"
trap 'rm -rf "$BUILD"' EXIT
OUT="$BUILD/test"

"$ROOT/tools/build_host_program.py" --out "$OUT" -- \
    -std=c++17 -O1 -g -Wall -Wextra -Werror -fno-omit-frame-pointer \
    -fsanitize=address,undefined -fno-sanitize-recover=undefined \
    -DDISPLAY_SPEED_HOST_TEST -I"$ROOT" -- \
    "$ROOT/display_speed.cpp" "$ROOT/tools/display_speed_host_test.cpp"

"$OUT"
