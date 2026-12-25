#!/usr/bin/env bash
# Build and run the host tests of the app-lifecycle building blocks (examples/factory/lifecycle/), of core/
# and of the parts of services/ and apps/ that need no watch.
#
# Every .cpp directly in lifecycle/ is a pure block (no ESP-IDF, Arduino or LVGL) and is built
# here; platform and UI halves live in lifecycle/platform/ and lifecycle/resources/ and are not.
# Tests are tools/lifecycle_test_*.cpp (one per block) plus the fake platform half
# (tools/lifecycle_test_platform.cpp), compiled with the address and UB sanitizers. Newer code keeps its tests
# beside it, in the tests/ folder of its part of core/, services/ and apps/, and is found there.
# What several tasks use at once, FailureRing, LineRing and Notifications, also runs under the thread sanitizer.
# Run from anywhere.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
# A folder of its own: another checkout may run its tests at the same time.
BUILD="$(mktemp -d "${TMPDIR:-/tmp}/lifecycle_host_test.XXXXXX")"
trap 'rm -rf "$BUILD"' EXIT
OUT="$BUILD/test"

BLOCKS=( "$ROOT"/lifecycle/*.cpp "$ROOT"/core/*/*.cpp "$ROOT"/services/*/*.cpp
         "$ROOT"/apps/*/application/*.cpp )
TESTS=( "$ROOT/tools/lifecycle_host_test.cpp" "$ROOT"/tools/lifecycle_test_*.cpp
        "$ROOT"/core/*/tests/*.cpp "$ROOT"/services/*/tests/*.cpp "$ROOT"/apps/*/tests/*.cpp )

# The shell and the services include headers of several parts at once: two of them must not define the same name.
for header in "$ROOT"/core/*/*.h "$ROOT"/services/*/*.h; do
    echo "#include \"${header#"$ROOT"/}\""
done > "$BUILD/all_headers.cpp"
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -I"$ROOT" -fsyntax-only "$BUILD/all_headers.cpp"
echo "  ok   headers_of_core_and_services_fit_together"

"${CXX:-c++}" -std=c++17 -O1 -g -Wall -Wextra -Werror -fno-omit-frame-pointer \
    -fsanitize=address,undefined -fno-sanitize-recover=undefined \
    -DLIFECYCLE_HOST_TEST -I"$ROOT" \
    "${BLOCKS[@]}" "${TESTS[@]}" -o "$OUT"

# The harness itself: a deliberately failing check must make the binary exit non-zero.
if "$OUT" --deliberate-failure > /dev/null; then
    echo "  FAIL harness_reports_failure: a failing check did not fail the run"
    exit 1
fi
echo "  ok   harness_reports_failure"

"$OUT"

"${CXX:-c++}" -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=thread -DLIFECYCLE_HOST_TEST -I"$ROOT" \
    "$ROOT/tools/lifecycle_host_test.cpp" "$ROOT/core/memory/failure_ring.cpp" \
    "$ROOT/core/memory/tests/failure_ring_test.cpp" "$ROOT/core/memory/tests/allocation_control.cpp" \
    "$ROOT/core/log/line_ring.cpp" "$ROOT/core/log/tests/line_ring_test.cpp" \
    "$ROOT/core/log/tests/line_ring_threads_test.cpp" \
    "$ROOT/services/notifications/notifications.cpp" "$ROOT/services/notifications/tests/notifications_test.cpp" \
    -o "$OUT.threads"
echo "FailureRing, LineRing and Notifications under the thread sanitizer:"
"$OUT.threads"
