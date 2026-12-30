#!/usr/bin/env bash
# Build and run the host tests: core/, the shell with the real app list, and the parts of services/ and apps/
# that need neither a watch nor LVGL. Run from anywhere.
#
# The tests are beside the code, in the tests/ folder of its part of core/, shell/, services/ and apps/, and are found
# there. Those of the web server are tools/lifecycle_test_web_*.cpp, as its files are not in such a part yet.
# Files of services/ that need the watch or the simulator are one folder deeper (esp/, sim/, hal/) and not built here,
# except for those in SIMULATED (test_folder.sh), and wifi_pause.cpp, a part of the chain a Bluetooth app takes.
# All of it is compiled with the address and undefined-behaviour sanitizers. The tests that start threads
# (tests_with_threads.sh) and the apps that do (apps_with_threads.sh) also run under the thread sanitizer.
# Only what changed is compiled again (build_host_program.py).
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/test_folder.sh"
OUT="$BUILD/test"

WEB_BLOCKS=( "$ROOT"/web_{requests,server_stop,stop_times,control_port,event_outbox}.cpp )
BLOCKS=( "$ROOT"/core/*/*.cpp "$ROOT"/services/*/*.cpp "$ROOT"/apps/*/application/*.cpp
         "${SIMULATED[@]/#/$ROOT/}" "$ROOT/services/wifi/hal/wifi_pause.cpp" "${WEB_BLOCKS[@]}" )
TESTS=( "$ROOT/tools/lifecycle_host_test.cpp" "$ROOT"/tools/lifecycle_test_web_*.cpp
        "$ROOT"/core/*/tests/*.cpp "$ROOT"/services/*/tests/*.cpp "$ROOT"/apps/*/tests/*.cpp )

# The shell and the services include headers of several parts at once: two of them must not define the same name.
for header in "$ROOT"/core/*/*.h "$ROOT"/services/*/*.h; do
    echo "#include \"${header#"$ROOT"/}\""
done | "$ROOT/tools/build_host_program.py" --stdin-as all_headers.cpp -- -std=c++17 -Wall -Wextra -Werror -I"$ROOT" --
echo "  ok   headers_of_core_and_services_fit_together"

# The apps themselves need LVGL, so the entries of those not rewritten yet are empty here. A rewritten app is here with
# its description, and has its empty screens in tests/no_screens.cpp.
BLOCKS+=( "$ROOT"/shell/old_apps/*.cpp "$ROOT/apps/app_list.cpp"
          "$ROOT/ui_kit/feedback.cpp" )                         # needs no LVGL; shell/feedback_wiring.cpp sets it
for SOURCE in "$ROOT"/shell/*.cpp; do
    case "$(basename "$SOURCE")" in
        # These need LVGL itself: run_lvgl_host_test.sh
        cover.cpp|ring_page.cpp|low_battery_page.cpp|dark_cover.cpp|dark_screen.cpp|last_screen.cpp|leaving_watch.cpp|lit_while_shown.cpp|sim_black_screen.cpp|steps_settings.cpp|usb_disk_overlay.cpp|watch_stage.cpp) ;;
        *) BLOCKS+=( "$SOURCE" ) ;;
    esac
done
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

hang=0
("$OUT" --deliberate-hang) > /dev/null 2>&1 || hang=$?
if [ "$hang" -ne 142 ]; then
    echo "  FAIL harness_ends_a_test_that_hangs: ended with $hang, not with SIGALRM"
    exit 1
fi
echo "  ok   harness_ends_a_test_that_hangs"

run_tests "$OUT"

# Under the thread sanitizer. What the tests use comes from a library, as in run_app_tests.sh, so neither a new test nor
# a new app needs a change here.
FLAGS=( -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=thread -DLIFECYCLE_HOST_TEST -DARDUINO_T_WATCH_S3_ULTRA
        -I"$ROOT" -I"$ROOT/shell/tests/lvgl_stub" )
LIBRARY=( "$ROOT"/core/*/*.cpp "$ROOT"/services/*/*.cpp
          "${SIMULATED[@]/#/$ROOT/}" "${WEB_BLOCKS[@]}" )
for SOURCE in "$ROOT"/core/*/tests/*.cpp "$ROOT"/services/*/tests/*.cpp; do
    if ! grep -q '^TEST(' "$SOURCE"; then LIBRARY+=( "$SOURCE" ); fi
done
"$ROOT/tools/build_host_program.py" --out "$BUILD/threads.a" -- "${FLAGS[@]}" -- "${LIBRARY[@]}"

TESTS=( "$ROOT/tools/lifecycle_host_test.cpp" )
"$ROOT/tools/tests_with_threads.sh" "$ROOT" > "$BUILD/tests_with_threads"
while read -r SOURCE; do TESTS+=( "$SOURCE" ); done < "$BUILD/tests_with_threads"
APPS=""
"$ROOT/tools/apps_with_threads.sh" "$ROOT/apps" > "$BUILD/apps_with_threads"
while read -r APP; do
    APPS="$APPS $(basename "$APP")"
    for SOURCE in "$APP"/domain/*.cpp "$APP"/application/*.cpp "$APP"/tests/*.cpp; do
        if [ -f "$SOURCE" ] && [ "$(basename "$SOURCE")" != no_screens.cpp ]; then TESTS+=( "$SOURCE" ); fi
    done
done < "$BUILD/apps_with_threads"
"$ROOT/tools/build_host_program.py" --out "$OUT.threads" -- "${FLAGS[@]}" -- "${TESTS[@]}" -- "$BUILD/threads.a"
echo "What several tasks use at once, and these apps, under the thread sanitizer:$APPS"
run_tests "$OUT.threads"
REACHED_THE_END=yes
