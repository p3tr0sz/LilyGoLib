#!/usr/bin/env bash
# Build and run the host tests: the building blocks in lifecycle/, core/, the shell with the real app list, and
# the parts of services/ and apps/ that need neither a watch nor LVGL. Run from anywhere.
#
# Every .cpp directly in lifecycle/ is a pure block (no ESP-IDF, Arduino or LVGL) and is built here;
# platform and UI halves live in lifecycle/platform/ and lifecycle/resources/ and are not. Their tests are
# tools/lifecycle_test_*.cpp with a fake platform half (tools/lifecycle_test_platform.cpp). Newer code keeps its
# tests beside it, in the tests/ folder of its part of core/, shell/, services/ and apps/, and is found there.
# Files of services/ that need the watch or the simulator are one folder deeper (esp/, sim/, hal/) and not built here.
# All of it is compiled with the address and undefined-behaviour sanitizers. What several tasks use at once,
# FailureRing, LineRing, Notifications, the simulator's PSRAM, the Bluetooth scanner and the app BLE Scanner, also runs
# under the thread sanitizer. Only what changed is compiled again (build_host_program.py).
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/test_folder.sh"
OUT="$BUILD/test"

BLOCKS=( "$ROOT"/lifecycle/*.cpp "$ROOT"/core/*/*.cpp "$ROOT"/services/*/*.cpp
         "$ROOT"/apps/*/application/*.cpp )
TESTS=( "$ROOT/tools/lifecycle_host_test.cpp" "$ROOT"/tools/lifecycle_test_*.cpp
        "$ROOT"/core/*/tests/*.cpp "$ROOT"/services/*/tests/*.cpp "$ROOT"/apps/*/tests/*.cpp )

# The shell and the services include headers of several parts at once: two of them must not define the same name.
for header in "$ROOT"/core/*/*.h "$ROOT"/services/*/*.h; do
    echo "#include \"${header#"$ROOT"/}\""
done | "$ROOT/tools/build_host_program.py" --stdin-as all_headers.cpp -- -std=c++17 -Wall -Wextra -Werror -I"$ROOT" --
echo "  ok   headers_of_core_and_services_fit_together"

# The apps themselves need LVGL, so the entries of those not rewritten yet are empty here. A rewritten app is here with
# its description, and has its empty screens in tests/no_screens.cpp.
BLOCKS+=( "$ROOT"/shell/*.cpp "$ROOT"/shell/old_apps/*.cpp "$ROOT/apps/app_list.cpp" )
for SOURCE in "$ROOT"/apps/*/domain/*.cpp; do
    if [ -f "$SOURCE" ]; then BLOCKS+=( "$SOURCE" ); fi
done
for SCREENS in "$ROOT"/apps/*/tests/no_screens.cpp; do
    if [ -f "$SCREENS" ]; then BLOCKS+=( "${SCREENS%/tests/no_screens.cpp}"/*_app.cpp ); fi
done
TESTS+=( "$ROOT"/shell/tests/*.cpp )

"$ROOT/tools/old_app_stubs.sh" | "$ROOT/tools/build_host_program.py" --out "$OUT" --stdin-as old_apps.cpp -- \
    -std=c++17 -O1 -g -Wall -Wextra -Werror -fno-omit-frame-pointer \
    -fsanitize=address,undefined -fno-sanitize-recover=undefined \
    -DLIFECYCLE_HOST_TEST -DARDUINO_T_WATCH_S3_ULTRA -I"$ROOT" -I"$ROOT/shell/tests/lvgl_stub" -- \
    "${BLOCKS[@]}" "${TESTS[@]}"

# The harness itself: a deliberately failing check must make the binary exit non-zero.
if "$OUT" --deliberate-failure > /dev/null; then
    echo "  FAIL harness_reports_failure: a failing check did not fail the run"
    exit 1
fi
echo "  ok   harness_reports_failure"

run_tests "$OUT"

"$ROOT/tools/build_host_program.py" --out "$OUT.threads" -- \
    -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=thread -DLIFECYCLE_HOST_TEST -I"$ROOT" -- \
    "$ROOT/tools/lifecycle_host_test.cpp" "$ROOT/core/memory/failure_ring.cpp" \
    "$ROOT"/services/memory/sim_psram*.cpp "$ROOT"/services/memory/tests/sim_psram*_test.cpp \
    "$ROOT/core/memory/tests/failure_ring_test.cpp" "$ROOT/core/memory/tests/allocation_control.cpp" \
    "$ROOT/core/log/line_ring.cpp" "$ROOT/core/log/tests/line_ring_test.cpp" \
    "$ROOT/core/log/tests/line_ring_threads_test.cpp" \
    "$ROOT/services/notifications/notifications.cpp" "$ROOT/services/notifications/tests/notifications_test.cpp" \
    "$ROOT"/services/bluetooth_scan/*.cpp "$ROOT"/services/bluetooth_scan/tests/*.cpp \
    "$ROOT"/apps/ble-scanner/domain/*.cpp "$ROOT"/apps/ble-scanner/application/*.cpp \
    "$ROOT"/apps/ble-scanner/tests/*_test.cpp
echo "FailureRing, LineRing, Notifications, the simulator's PSRAM, the Bluetooth scanner and BLE Scanner" \
     "under the thread sanitizer:"
run_tests "$OUT.threads"
REACHED_THE_END=yes
