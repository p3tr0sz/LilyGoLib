#!/usr/bin/env bash
# Build and run the host tests of the parts of ui_kit/ that decide something and need no LVGL screen.
#
# Each ui_kit/tests/<name>_test.cpp tests ui_kit/<name>.cpp and is found here by itself. The names of
# LVGL's events come from ui_kit/tests/lvgl_stub. Compiled with the address and UB sanitizers. Run from anywhere.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="$(mktemp -d "${TMPDIR:-/tmp}/ui_kit_host_test.XXXXXX")"
trap 'rm -rf "$BUILD"' EXIT

SOURCES=( "$ROOT/tools/lifecycle_host_test.cpp" )       # main()
for TEST in "$ROOT"/ui_kit/tests/*_test.cpp; do
    SOURCES+=( "$TEST" "$ROOT/ui_kit/$(basename "$TEST" _test.cpp).cpp" )
done

"$ROOT/tools/build_host_program.py" --out "$BUILD/test" -- \
    -std=c++17 -O1 -g -Wall -Wextra -Werror -fno-omit-frame-pointer \
    -fsanitize=address,undefined -fno-sanitize-recover=undefined \
    -DLIFECYCLE_HOST_TEST -I"$ROOT" -I"$ROOT/ui_kit/tests/lvgl_stub" -- "${SOURCES[@]}"

"$BUILD/test"
