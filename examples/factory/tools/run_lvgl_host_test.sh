#!/usr/bin/env bash
# Tests of ui_kit/ that need LVGL's own events (ui_kit/tests/lvgl/): touch, encoder and keyboard are
# scripted, and so is the clock. They need no simulator, but LVGL's sources, which are not in this
# repository, and build them once (later runs reuse that): so run_checks.sh does not run these tests.
#
#   tools/run_lvgl_host_test.sh <LVGL folder> [<LVGL folder of another version>...]
#
# The watch and the simulator have different versions, both below LilyGoLib-PlatformIO/.pio/libdeps:
# twatch_ultra/lvgl and emulator_watch_ultra/lvgl.
set -euo pipefail

[ $# -gt 0 ] || { sed -n '2,10p' "$0"; exit 2; }
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
# LVGL's defaults, with what matters here as in src/lv_conf.h; memory from the C library, so the address
# sanitizer sees a use after free.
SETTINGS=( -DLV_CONF_SKIP -DLV_DEF_REFR_PERIOD=16 -DLV_USE_STDLIB_MALLOC=LV_STDLIB_CLIB )

build_lvgl() {      # <LVGL folder> <build folder>
    mkdir -p "$2"
    (cd "$2" && find "$1/src" -name '*.c' -print0 |
        xargs -0 -P 4 -n 20 "${CC:-cc}" -c -O1 -g -w "${SETTINGS[@]}")
    ar -rcs "$2/lvgl.a" "$2"/*.o 2> /dev/null
}

for FOLDER in "$@"; do
    LVGL="$(cd "$FOLDER" && pwd)"
    VERSION="$(sed -n 's/.*"version": *"\([0-9.]*\)".*/\1/p' "$LVGL/library.json" | head -1)"
    BUILD="${TMPDIR:-/tmp}/lvgl_host_test/$VERSION"
    [ -f "$BUILD/lvgl.a" ] || build_lvgl "$LVGL" "$BUILD"

    TEST="$(mktemp "$BUILD/test.XXXXXX")"
    "${CXX:-c++}" -std=c++17 -O1 -g -Wall -Wextra -Werror -Wno-deprecated-declarations \
        -fno-omit-frame-pointer \
        -fsanitize=address,undefined -fno-sanitize-recover=undefined \
        -DLIFECYCLE_HOST_TEST -DLVGL_HOST_TEST "${SETTINGS[@]}" -I"$ROOT" -isystem "$LVGL" \
        "$ROOT/tools/lifecycle_host_test.cpp" "$ROOT"/ui_kit/*.cpp "$ROOT"/ui_kit/tests/lvgl/*.cpp \
        "$BUILD/lvgl.a" -o "$TEST"
    echo "LVGL $VERSION:"
    RESULT=0; "$TEST" || RESULT=$?
    rm -rf "$TEST" "$TEST.dSYM"
    [ "$RESULT" = 0 ] || exit "$RESULT"
done
