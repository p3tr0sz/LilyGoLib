#!/usr/bin/env bash
# Build and run the host tests of the app-lifecycle building blocks (examples/factory/lifecycle/).
#
# Every .cpp directly in lifecycle/ is a pure block (no ESP-IDF, Arduino or LVGL) and is built
# here; platform and UI halves live in lifecycle/platform/ and lifecycle/resources/ and are not.
# Tests are tools/lifecycle_test_*.cpp (one per block) plus the fake platform half
# (tools/lifecycle_test_platform.cpp), compiled with the address and UB sanitizers. Run from anywhere.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${TMPDIR:-/tmp}/lifecycle_host_test"

BLOCKS=( "$ROOT"/lifecycle/*.cpp )
TESTS=( "$ROOT/tools/lifecycle_host_test.cpp" "$ROOT"/tools/lifecycle_test_*.cpp )

# The app contract, the shell and the real app list. The apps themselves need LVGL, so the entries of
# those not rewritten yet are empty here, made from the names shell/old_apps/ uses.
OLD_APPS="$OUT.old_apps.cpp"
{
    echo '#include "shell/old_app_adapter.h"'
    grep -hoE 'extern app_t [a-z0-9_]+' "$ROOT"/shell/old_apps/*.cpp | sort -u | sed 's/^extern //; s/$/ = {};/'
    grep -hoE 'extern const app_resource_t \*const [a-z0-9_]+\[\]' "$ROOT"/shell/old_apps/*.cpp | sort -u | sed 's/$/ = { nullptr };/'
} > "$OLD_APPS"
BLOCKS+=( "$ROOT"/core/*/*.cpp "$ROOT"/shell/*.cpp "$ROOT"/shell/old_apps/*.cpp "$ROOT/apps/app_list.cpp" "$OLD_APPS" \
          "$ROOT"/apps/*/application/*.cpp )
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
