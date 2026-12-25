#!/usr/bin/env bash
# Build and run the host tests: the building blocks in lifecycle/, core/, the shell with the real app list,
# and the parts of the apps that need no LVGL. Run from anywhere.
#
# Every .cpp directly in lifecycle/ is a pure block (no ESP-IDF, Arduino or LVGL) and is built here;
# platform and UI halves live in lifecycle/platform/ and lifecycle/resources/ and are not. Their tests are
# tools/lifecycle_test_*.cpp with a fake platform half (tools/lifecycle_test_platform.cpp). Tests of the
# other folders are next to the code: core/*/tests/, shell/tests/, apps/*/tests/. All of it is compiled
# with the address and undefined-behaviour sanitizers.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${TMPDIR:-/tmp}/lifecycle_host_test"

BLOCKS=( "$ROOT"/lifecycle/*.cpp )
TESTS=( "$ROOT/tools/lifecycle_host_test.cpp" "$ROOT"/tools/lifecycle_test_*.cpp )

# The apps themselves need LVGL, so the entries of those not rewritten yet are empty here.
OLD_APPS="$OUT.old_apps.cpp"
"$ROOT/tools/old_app_stubs.sh" > "$OLD_APPS"
BLOCKS+=( "$ROOT"/core/*/*.cpp "$ROOT"/shell/*.cpp "$ROOT"/shell/old_apps/*.cpp "$ROOT/apps/app_list.cpp" "$OLD_APPS" \
          "$ROOT"/apps/*/application/*.cpp "$ROOT"/apps/*/domain/*.cpp "$ROOT/apps/qr-code/qr_code_app.cpp" )
TESTS+=( "$ROOT"/core/*/tests/*.cpp "$ROOT"/shell/tests/*.cpp "$ROOT"/apps/*/tests/*.cpp )

"${CXX:-c++}" -std=c++17 -O1 -g -Wall -Wextra -Werror -fno-omit-frame-pointer \
    -fsanitize=address,undefined -fno-sanitize-recover=undefined \
    -DLIFECYCLE_HOST_TEST -DARDUINO_T_WATCH_S3_ULTRA -I"$ROOT" -I"$ROOT/shell/tests/lvgl_stub" \
    "${BLOCKS[@]}" "${TESTS[@]}" -o "$OUT"

# The harness itself: a deliberately failing check must make the binary exit non-zero.
if "$OUT" --deliberate-failure > /dev/null; then
    echo "  FAIL harness_reports_failure: a failing check did not fail the run"
    exit 1
fi
echo "  ok   harness_reports_failure"

exec "$OUT"
