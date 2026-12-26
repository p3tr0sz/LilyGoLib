#!/usr/bin/env bash
# Build and run the host tests: the building blocks in lifecycle/, core/, the shell with the real app list, and
# the parts of services/ and apps/ that need neither a watch nor LVGL. Run from anywhere.
#
# Every .cpp directly in lifecycle/ is a pure block (no ESP-IDF, Arduino or LVGL) and is built here;
# platform and UI halves live in lifecycle/platform/ and lifecycle/resources/ and are not, except for the chain a
# Bluetooth app takes. Their tests are tools/lifecycle_test_*.cpp with a fake platform half
# (tools/lifecycle_test_platform.cpp). Newer code keeps its tests beside it, in the tests/ folder of its part of core/,
# shell/, services/ and apps/, and is found there.
# Files of services/ that need the watch or the simulator are one folder deeper (esp/, sim/, hal/) and not built here,
# except for the simulator's board lock, which web_requests.cpp and LockBreak are tested with.
# All of it is compiled with the address and undefined-behaviour sanitizers. What several tasks use at once,
# FailureRing, LineRing, Notifications, RecallablePart, PausableWork, the UI job queue, web_requests,
# web_server_stop, EventOutbox and the background scans, also runs under the thread sanitizer.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
# A folder of its own: another checkout may run its tests at the same time.
BUILD="$(mktemp -d "${TMPDIR:-/tmp}/lifecycle_host_test.XXXXXX")"
trap 'rm -rf "$BUILD"' EXIT
OUT="$BUILD/test"

BLOCKS=( "$ROOT"/lifecycle/*.cpp "$ROOT"/core/*/*.cpp "$ROOT"/services/*/*.cpp
         "$ROOT"/apps/*/application/*.cpp "$ROOT/services/board/sim/board_lock.cpp"
         "$ROOT"/web_{requests,server_stop,event_outbox}.cpp
         "$ROOT"/lifecycle/resources/{wifi_yields_to_bluetooth,wifi_pause}.cpp )
TESTS=( "$ROOT/tools/lifecycle_host_test.cpp" "$ROOT"/tools/lifecycle_test_*.cpp
        "$ROOT"/core/*/tests/*.cpp "$ROOT"/services/*/tests/*.cpp "$ROOT"/apps/*/tests/*.cpp )

# The shell and the services include headers of several parts at once: two of them must not define the same name.
for header in "$ROOT"/core/*/*.h "$ROOT"/services/*/*.h; do
    echo "#include \"${header#"$ROOT"/}\""
done > "$BUILD/all_headers.cpp"
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -I"$ROOT" -fsyntax-only "$BUILD/all_headers.cpp"
echo "  ok   headers_of_core_and_services_fit_together"

# The apps themselves need LVGL, so the entries of those not rewritten yet are empty here.
OLD_APPS="$OUT.old_apps.cpp"
"$ROOT/tools/old_app_stubs.sh" > "$OLD_APPS"
BLOCKS+=( "$ROOT"/shell/*.cpp "$ROOT"/shell/old_apps/*.cpp "$ROOT/apps/app_list.cpp" "$OLD_APPS" )
TESTS+=( "$ROOT"/shell/tests/*.cpp )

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

hang=0
("$OUT" --deliberate-hang) > /dev/null 2>&1 || hang=$?
if [ "$hang" -ne 142 ]; then
    echo "  FAIL harness_ends_a_test_that_hangs: ended with $hang, not with SIGALRM"
    exit 1
fi
echo "  ok   harness_ends_a_test_that_hangs"

"$OUT"

"${CXX:-c++}" -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=thread -DLIFECYCLE_HOST_TEST -I"$ROOT" \
    "$ROOT/tools/lifecycle_host_test.cpp" "$ROOT/core/memory/failure_ring.cpp" \
    "$ROOT/core/memory/tests/failure_ring_test.cpp" "$ROOT/core/memory/tests/allocation_control.cpp" \
    "$ROOT/core/log/line_ring.cpp" "$ROOT/core/log/tests/line_ring_test.cpp" \
    "$ROOT/core/log/tests/line_ring_threads_test.cpp" \
    "$ROOT/services/notifications/notifications.cpp" "$ROOT/services/notifications/tests/notifications_test.cpp" \
    "$ROOT"/lifecycle/{recallable_part,part_hold,watch_parts,one_owner_part,owner_claim,resource_counter}.cpp \
    "$ROOT"/lifecycle/{refusal_switch,resource_chain,app_lease,app_resource}.cpp \
    "$ROOT/tools/lifecycle_test_recallable_part.cpp" \
    "$ROOT"/core/lifecycle/{pausable_work,lock_break}.cpp "$ROOT/core/lifecycle/tests/pausable_work_test.cpp" \
    "$ROOT/lifecycle/ui_job_queue.cpp" "$ROOT/tools/lifecycle_test_ui_job_queue.cpp" \
    "$ROOT/services/board/sim/board_lock.cpp" "$ROOT/web_requests.cpp" "$ROOT/tools/lifecycle_test_web_requests.cpp" \
    "$ROOT/web_server_stop.cpp" "$ROOT/tools/lifecycle_test_web_server_stop.cpp" \
    "$ROOT/web_event_outbox.cpp" "$ROOT/tools/lifecycle_test_web_event_outbox.cpp" \
    "$ROOT/services/background_scans/background_scans.cpp" \
    "$ROOT/services/background_scans/tests/background_scans_test.cpp" \
    -o "$OUT.threads"
echo "What several tasks use at once, under the thread sanitizer:"
"$OUT.threads"
