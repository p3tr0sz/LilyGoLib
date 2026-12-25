#!/usr/bin/env bash
# Tests that need LVGL's own events: of ui_kit/ and the shell's app host (tests/lvgl/ in each) and of the
# screens of the apps (apps/<id>/tests/lvgl/). Touch, encoder and keyboard are scripted, and so is the clock.
# They need no simulator, but LVGL's sources, which are not in this repository: so run_checks.sh does not run
# these tests. The first run in a worktree compiles all of LVGL.
#
#   tools/run_lvgl_host_test.sh <LVGL folder> [<LVGL folder of another version>...]
#
# The watch and the simulator have different versions, both below LilyGoLib-PlatformIO/.pio/libdeps:
# twatch_ultra/lvgl and emulator_watch_ultra/lvgl.
set -euo pipefail

[ $# -gt 0 ] || { sed -n '2,11p' "$0"; exit 2; }
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
# LVGL's defaults, with what matters here as in src/lv_conf.h; memory from the C library, so the address
# sanitizer sees a use after free, also one by LVGL itself.
SETTINGS=( -DLV_CONF_SKIP -DLV_DEF_REFR_PERIOD=16 -DLV_USE_STDLIB_MALLOC=LV_STDLIB_CLIB -DLV_USE_QRCODE=1 )
LVGL_FLAGS=( -O1 -g -w -fno-omit-frame-pointer -fsanitize=address "${SETTINGS[@]}" )
BUILD="$(mktemp -d "${TMPDIR:-/tmp}/lvgl_host_test.XXXXXX")"
trap 'rm -rf "$BUILD"' EXIT

build_lvgl() {      # <LVGL folder>
    local sources=() source
    while IFS= read -r source; do sources+=( "$source" ); done < <(find "$1/src" -name '*.c' | sort)
    "$ROOT/tools/build_host_program.py" --out "$BUILD/lvgl.a" -- "${LVGL_FLAGS[@]}" -- "${sources[@]}"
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
    build_lvgl "$LVGL"
    "$ROOT/tools/build_host_program.py" --out "$BUILD/test" -- \
        -std=c++17 -O1 -g -Wall -Wextra -Werror -Wno-deprecated-declarations \
        -fno-omit-frame-pointer \
        -fsanitize=address,undefined -fno-sanitize-recover=undefined \
        -DLIFECYCLE_HOST_TEST -DLVGL_HOST_TEST "${SETTINGS[@]}" -I"$ROOT" -isystem "$LVGL" -- \
        "$ROOT/tools/lifecycle_host_test.cpp" "$ROOT"/ui_kit/*.cpp "$ROOT"/ui_kit/tests/lvgl/*.cpp \
        "$ROOT/shell/app_host.cpp" "$ROOT"/shell/tests/lvgl/*.cpp ${APPS[@]+"${APPS[@]}"} \
        -- "$BUILD/lvgl.a"
    echo "LVGL $VERSION:"
    "$BUILD/test"
done
