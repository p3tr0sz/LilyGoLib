#!/usr/bin/env bash
# Build and run the host tests of the app-lifecycle building blocks (examples/factory/lifecycle/).
#
# Only the pure blocks are built: no ESP-IDF, Arduino or LVGL. Tests are compiled with the
# address and undefined-behaviour sanitizers. Run from anywhere.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${TMPDIR:-/tmp}/lifecycle_host_test"

# The pure blocks under test, then their tests (one tools/lifecycle_test_<block>.cpp each) and the
# fake platform half (internal RAM, log) that stands in for lifecycle_platform_{esp,sim}.cpp.
BLOCKS=(
    "$ROOT/lifecycle/app_resource.cpp"
    "$ROOT/lifecycle/resource_counter.cpp"
    "$ROOT/lifecycle/resource_chain.cpp"
    "$ROOT/lifecycle/app_lease.cpp"
    "$ROOT/lifecycle/open_app_lease.cpp"
    "$ROOT/lifecycle/ram_watch.cpp"
)
TESTS=(
    "$ROOT/tools/lifecycle_host_test.cpp"
    "$ROOT/tools/lifecycle_test_platform.cpp"
    "$ROOT/tools/lifecycle_test_fakes.cpp"
    "$ROOT/tools/lifecycle_test_resource_counter.cpp"
    "$ROOT/tools/lifecycle_test_resource_chain.cpp"
    "$ROOT/tools/lifecycle_test_app_lease.cpp"
    "$ROOT/tools/lifecycle_test_resource_scope.cpp"
    "$ROOT/tools/lifecycle_test_open_app_lease.cpp"
    "$ROOT/tools/lifecycle_test_ram_watch.cpp"
)

"${CXX:-c++}" -std=c++17 -O1 -g -Wall -Wextra -Werror -fno-omit-frame-pointer \
    -fsanitize=address,undefined -fno-sanitize-recover=undefined \
    -DLIFECYCLE_HOST_TEST -I"$ROOT" \
    ${BLOCKS[@]+"${BLOCKS[@]}"} "${TESTS[@]}" -o "$OUT"

# The harness itself: a deliberately failing check must make the binary exit non-zero.
if "$OUT" --deliberate-failure > /dev/null; then
    echo "  FAIL harness_reports_failure: a failing check did not fail the run"
    exit 1
fi
echo "  ok   harness_reports_failure"

exec "$OUT"
