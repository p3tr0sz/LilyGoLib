#!/usr/bin/env bash
# Builds and runs only the tests of one app, for quick work on it: domain/, application/ and tests/, and with
# LVGL ui/ and tests/lvgl/. Everything else it gets as a library, of which the linker takes what is asked for: core/,
# the services without their hardware, and the fakes of their tests. An app that needs more does not link: it is not
# isolated.
#
#   tools/run_app_tests.sh <id> [<LVGL folder>...]
#
# Without an LVGL folder it takes the watch's from LilyGoLib-PlatformIO beside this repository, if that is there.
# run_checks.sh runs the tests of all apps, except those with LVGL (run_lvgl_host_test.sh).
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
APP="$ROOT/apps/${1:-}"
[ $# -gt 0 ] && [ -n "$1" ] && [ -d "$APP" ] || {
    sed -n '2,10p' "$0"
    echo "apps:" "$(cd "$ROOT/apps" && echo */)"
    exit 2
}
shift
. "$ROOT/tools/test_folder.sh"
. "$ROOT/tools/lvgl_program.sh"

# As in run_lifecycle_host_test.sh, so both use the same objects.
FLAGS=( -std=c++17 -O1 -g -Wall -Wextra -Werror -fno-omit-frame-pointer
        -fsanitize=address,undefined -fno-sanitize-recover=undefined
        -DLIFECYCLE_HOST_TEST -DARDUINO_T_WATCH_S3_ULTRA -I"$ROOT" -I"$ROOT/shell/tests/lvgl_stub" )

add_existing() {    # <file>...: to SOURCES
    local source
    for source in "$@"; do
        if [ -f "$source" ]; then SOURCES+=( "$source" ); fi
    done
}

add_fakes() {       # <file>...: those without a test of their own, to SOURCES
    local source
    for source in "$@"; do
        if [ -f "$source" ] && ! grep -q '^TEST(' "$source"; then SOURCES+=( "$source" ); fi
    done
}

has_tests() {       # <file>...
    grep -qs '^TEST(' "$@"
}

without_lvgl() {
    SOURCES=()
    add_existing "$ROOT"/core/*/*.cpp "$ROOT"/services/*/*.cpp "${SIMULATED[@]/#/$ROOT/}"
    add_fakes "$ROOT"/core/*/tests/*.cpp "$ROOT"/services/*/tests/*.cpp
    add_existing "$ROOT/shell/tests/fake_board.cpp"     # board_has_...(), which its description may name
    if [ -f "$APP/tests/no_screens.cpp" ]; then        # the lists of resources that its description may name
        "$ROOT/tools/old_app_stubs.sh" > "$BUILD/resource_lists.cpp"
        SOURCES+=( "$BUILD/resource_lists.cpp" )
    fi
    "$ROOT/tools/build_host_program.py" --out "$BUILD/shared.a" -- "${FLAGS[@]}" -- "${SOURCES[@]}"

    SOURCES=( "$ROOT/tools/lifecycle_host_test.cpp" )
    add_existing "$APP"/domain/*.cpp "$APP"/application/*.cpp "$APP"/tests/*.cpp
    if [ -f "$APP/tests/no_screens.cpp" ]; then add_existing "$APP"/*_app.cpp; fi
    "$ROOT/tools/build_host_program.py" --out "$BUILD/test" -- "${FLAGS[@]}" -- "${SOURCES[@]}" -- "$BUILD/shared.a"
    run_tests "$BUILD/test"
}

with_lvgl() {       # [<LVGL folder>...]
    local lvgl="$ROOT/../../../LilyGoLib-PlatformIO/.pio/libdeps/twatch_ultra/lvgl"
    if [ $# = 0 ] && [ -d "$lvgl" ]; then set -- "$lvgl"; fi
    if [ $# = 0 ]; then
        echo "not run: tests/lvgl/ needs an LVGL folder"
        has_tests "${TESTS[@]}" || exit 1              # nothing was tested at all
        return
    fi
    SOURCES=()
    add_existing "$ROOT"/ui_kit/*.cpp
    add_fakes "$ROOT"/ui_kit/tests/lvgl/*.cpp
    LIBRARY=( "${SOURCES[@]}" )
    SOURCES=()
    add_app "$APP"
    for lvgl in "$@"; do run_on_lvgl "$lvgl"; done
}

TESTS=( "$APP"/tests/*_test.cpp )
LVGL_TESTS=( "$APP"/tests/lvgl/*_test.cpp )
has_tests "${TESTS[@]}" || has_tests "${LVGL_TESTS[@]}" || { echo "apps/$(basename "$APP") has no tests"; exit 1; }
if has_tests "${TESTS[@]}"; then without_lvgl; fi
if has_tests "${LVGL_TESTS[@]}"; then with_lvgl "$@"; fi
REACHED_THE_END=yes
