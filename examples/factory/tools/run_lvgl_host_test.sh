#!/usr/bin/env bash
# Tests that need LVGL's own events: of ui_kit/ and the shell's app host (tests/lvgl/ in each) and of the
# screens of the apps (apps/<id>/tests/lvgl/). Touch, encoder and keyboard are scripted, and so is the clock.
# They need no simulator, but LVGL's sources, which are not in this repository, and build them once (later
# runs reuse that): so run_checks.sh does not run these tests.
#
#   tools/run_lvgl_host_test.sh <LVGL folder> [<LVGL folder of another version>...]
#
# The watch and the simulator have different versions, both below LilyGoLib-PlatformIO/.pio/libdeps:
# twatch_ultra/lvgl and emulator_watch_ultra/lvgl.
set -euo pipefail

[ $# -gt 0 ] || { sed -n '2,11p' "$0"; exit 2; }
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
# LVGL's defaults, with what matters here as in src/lv_conf.h; memory from ui_kit/tests/lvgl/lvgl_memory.cpp, which
# counts what it refuses, so LVGL's own check for that is off.
SETTINGS=( -DLV_CONF_SKIP -DLV_DEF_REFR_PERIOD=16 -DLV_USE_STDLIB_MALLOC=LV_STDLIB_CUSTOM -DLV_USE_QRCODE=1
           -DLV_USE_ASSERT_NULL=1 -DLV_USE_ASSERT_MALLOC=0 "-DLV_ASSERT_HANDLER=__builtin_trap();" )
LVGL_FLAGS=( -O1 -g -w -fno-omit-frame-pointer -fsanitize=address "${SETTINGS[@]}" )
FLAGS_ID="$(printf '%s ' "${LVGL_FLAGS[@]}" | cksum | cut -d' ' -f1)"       # other flags, another build

build_lvgl() {      # <LVGL folder> <build folder>
    mkdir -p "$2"
    (cd "$2" && find "$1/src" -name '*.c' -print0 |
        xargs -0 -P 4 -n 20 "${CC:-cc}" -c "${LVGL_FLAGS[@]}")
    ar -rcs "$2/lvgl.a" "$2"/*.o 2> /dev/null
}

# An app comes with everything of its own that needs no hardware.
APPS=()
for TESTS in "$ROOT"/apps/*/tests/lvgl; do
    [ -d "$TESTS" ] || continue
    for PART in domain application ui tests/lvgl; do
        for SOURCE in "${TESTS%/tests/lvgl}/$PART"/*.cpp; do
            if [ -f "$SOURCE" ]; then APPS+=( "$SOURCE" ); fi
        done
    done
done

for FOLDER in "$@"; do
    LVGL="$(cd "$FOLDER" && pwd)"
    VERSION="$(sed -n 's/.*"version": *"\([0-9.]*\)".*/\1/p' "$LVGL/library.json" | head -1)"
    BUILD="${TMPDIR:-/tmp}/lvgl_host_test/$VERSION-$FLAGS_ID"
    [ -f "$BUILD/lvgl.a" ] || build_lvgl "$LVGL" "$BUILD"

    TEST="$(mktemp "$BUILD/test.XXXXXX")"
    "${CXX:-c++}" -std=c++17 -O1 -g -Wall -Wextra -Werror -Wno-deprecated-declarations \
        -fno-omit-frame-pointer \
        -fsanitize=address,undefined -fno-sanitize-recover=undefined \
        -DLIFECYCLE_HOST_TEST -DLVGL_HOST_TEST "${SETTINGS[@]}" -I"$ROOT" -isystem "$LVGL" \
        "$ROOT/tools/lifecycle_host_test.cpp" "$ROOT"/ui_kit/*.cpp "$ROOT"/ui_kit/tests/lvgl/*.cpp \
        "$ROOT"/core/app/*.cpp "$ROOT/shell/app_host.cpp" "$ROOT"/shell/tests/lvgl/*.cpp ${APPS[@]+"${APPS[@]}"} \
        "$ROOT/services/bluetooth_scan/advertisement.cpp" \
        "$BUILD/lvgl.a" -o "$TEST"
    echo "LVGL $VERSION:"
    RESULT=0; "$TEST" || RESULT=$?
    rm -rf "$TEST" "$TEST.dSYM"
    [ "$RESULT" = 0 ] || exit "$RESULT"
done
