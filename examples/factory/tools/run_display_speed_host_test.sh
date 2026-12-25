#!/usr/bin/env bash
# Build and run the host test of the "Display speed" setting (examples/factory/display_speed.cpp).
#
# The setting is plain C++ apart from its config file and the log, which the test fakes
# (tools/display_speed_host_test.cpp). Compiled with the address and UB sanitizers. Run from anywhere.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${TMPDIR:-/tmp}/display_speed_host_test"

"${CXX:-c++}" -std=c++17 -O1 -g -Wall -Wextra -Werror -fno-omit-frame-pointer \
    -fsanitize=address,undefined -fno-sanitize-recover=undefined \
    -DDISPLAY_SPEED_HOST_TEST -I"$ROOT" \
    "$ROOT/display_speed.cpp" "$ROOT/tools/display_speed_host_test.cpp" -o "$OUT"

exec "$OUT"
