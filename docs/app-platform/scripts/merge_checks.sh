#!/usr/bin/env bash
# merge_checks.sh <name> [env...]: all checks of the merged branch in main/, results in main/checks/<name>/.
# Envs are firmware builds besides the simulator (default: twatch_ultra). Ports 8180 to 8196.
set -uo pipefail
B=/Users/piotrbartkiewicz/Development/app-platform-build
NAME="$1"; shift; ENVS=("${@:-twatch_ultra}")
OUT="$B/main/checks/$NAME"; rm -rf "$OUT"; mkdir -p "$OUT/tmp"; export TMPDIR="$OUT/tmp"
F="$B/main/LilyGoLib/examples/factory"; T="$F/tools"; PIO="$B/main/LilyGoLib-PlatformIO/.pio"
PROGRAM="$OUT/program"; PIDS=()
trap 'kill ${PIDS[@]+"${PIDS[@]}"} 2>/dev/null' EXIT
step() { local n="$1"; shift; "$@" > "$OUT/$n.log" 2>&1; local rc=$?; echo "$(date +%H:%M:%S) $n rc=$rc  $(grep -aE '[0-9]+ passed|, [0-9]+ failed|^RAM:|^Flash:|differ|identical|same' "$OUT/$n.log" | tail -n 2 | cut -c1-120 | tr '\n' ' ')" | tee -a "$OUT/summary.txt"; return $rc; }
sim() {   # <name> <port>: a simulator with a fresh card, local time zone
  local run="$OUT/run-$1"; mkdir -p "$run"; "$T/make_test_card.sh" "$run" >/dev/null
  (cd "$run" && TWATCH_SIM_WEB_PORT="$2" exec "$PROGRAM" > "$OUT/$1.sim.log" 2>&1) & PIDS+=($!)
  for _ in $(seq 60); do curl -s -m 2 -o /dev/null "http://localhost:$2/api/caps" && return 0; sleep 1; done; echo "$1: simulator does not answer" | tee -a "$OUT/summary.txt"; return 1; }
echo "$(git -C "$F" log --oneline -1)" | tee "$OUT/summary.txt"
# checks_base.txt: the commit up to which new exceptions and larger sizes are agreed. The coordinator moves it on after each merge that was looked at.
step run_checks "$T/run_checks.sh" "$(cat "$B/checks_base.txt")"
step fido2 "$T/run_fido2_host_test.sh"
step sim_build "$B/build.sh" main emulator_watch_ultra || exit 1
cp "$PIO/build-emulator_watch_ultra/emulator_watch_ultra/program" "$PROGRAM"
# Shared code may use what only the watch UI has: that shows when the other boards link, and on a Mac without a firmware build.
for e in emulator_twatchs3 emulator_lora_pager; do step "build_$e" "$B/build.sh" main "$e"; done
[ -x "$T/run_lvgl_host_test.sh" ] && step lvgl_events "$T/run_lvgl_host_test.sh" "$PIO/libdeps/emulator_watch_ultra/lvgl" "$PIO/libdeps/twatch_ultra/lvgl"
sim api 8180 && step api_simulator node "$T/web_api_test.mjs" --url http://localhost:8180 --dev-pin
[ -f "$T/app_order_restart_test.mjs" ] && step order_restart node "$T/app_order_restart_test.mjs" "$PROGRAM" 8184
step hold_rows node "$T/hold_rows_test.mjs" "$PROGRAM" 8181
[ -f "$T/last_screen_test.mjs" ] && step last_screen node "$T/last_screen_test.mjs" "$PROGRAM" 8192
[ -f "$T/low_battery_test.mjs" ] && step low_battery node "$T/low_battery_test.mjs" "$PROGRAM" 8193
[ -f "$T/steps_screen_test.mjs" ] && step steps_screen node "$T/steps_screen_test.mjs" "$PROGRAM" 8194
[ -f "$T/steps_saved_at_the_end_test.mjs" ] && step steps_saved node "$T/steps_saved_at_the_end_test.mjs" "$PROGRAM" 8195
[ -f "$T/face_corners_test.mjs" ] && step face_corners node "$T/face_corners_test.mjs" "$PROGRAM" 8194
step app_list_drag node "$T/app_list_drag_test.mjs" "$PROGRAM" 8182
[ -f "$T/lvgl_memory_test.mjs" ] && step lvgl_memory node "$T/lvgl_memory_test.mjs" "$PROGRAM" 8187
[ -f "$T/app_leaks_test.mjs" ] && step app_leaks node "$T/app_leaks_test.mjs" "$PROGRAM" 8188
[ -f "$T/missed_alarm_restart_test.mjs" ] && step missed_alarm_restart node "$T/missed_alarm_restart_test.mjs" "$PROGRAM" 8189
[ -f "$T/alarm_file_and_notice_test.mjs" ] && step alarm_file_and_notice node "$T/alarm_file_and_notice_test.mjs" "$PROGRAM" 8190
# The scenes of the apps, one after the other: each starts its own simulator.
for t in "$F"/apps/*/tests/*_test.mjs; do step "scene_$(basename "$t" _test.mjs)" node "$t" "$PROGRAM" 8196; done
# About 25 minutes, so beside the rest; its result is waited for at the end.
[ -f "$T/dark_app_test.mjs" ] && { step dark_app node "$T/dark_app_test.mjs" "$PROGRAM" 8191 & DARK=$!; }
mkdir -p "$OUT/run-mock"; (cd "$T" && exec node web_mock_device.mjs --dev --port 8185 --root "$OUT/run-mock" > "$OUT/mock.log" 2>&1) & PIDS+=($!); sleep 2
step api_mock node "$T/web_api_test.mjs" --url http://localhost:8185 --dev-pin
step ui_mock node "$T/web_ui_test.mjs" --url http://localhost:8185
sim ui 8183 && step ui_simulator node "$T/web_ui_test.mjs" --url http://localhost:8183
step take_shots "$B/shots.sh" "$PROGRAM" 8186 "$OUT/screens"
step compare_shots node "$T/app_screenshots.mjs" compare "$B/baseline/screens" "$OUT/screens"
for e in "${ENVS[@]}"; do step "build_$e" "$B/build.sh" main "$e"; done
[ -n "${DARK:-}" ] && wait "$DARK"
echo "$(date +%H:%M:%S) end" | tee -a "$OUT/summary.txt"
