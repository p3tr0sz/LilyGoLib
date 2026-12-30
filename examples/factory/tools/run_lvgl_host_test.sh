#!/usr/bin/env bash
# Tests that need LVGL's own events: of ui_kit/ and the shell's app host (tests/lvgl/ in each) and of the
# screens of the apps (apps/<id>/tests/lvgl/). Touch, encoder and keyboard are scripted, and so is the clock.
# They need no simulator. The first run in a worktree compiles all of LVGL.
# Not in run_checks.sh: needs LVGL's sources, which are not in this repository.
#
#   tools/run_lvgl_host_test.sh <LVGL folder> [<LVGL folder of another version>...]
#
# The watch and the simulator have different versions, both below LilyGoLib-PlatformIO/.pio/libdeps:
# twatch_ultra/lvgl and emulator_watch_ultra/lvgl.
set -euo pipefail

[ $# -gt 0 ] || { sed -n '2,10p' "$0"; exit 2; }
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/test_folder.sh"
. "$ROOT/tools/lvgl_program.sh"

SOURCES=( "$ROOT"/ui_kit/*.cpp "$ROOT"/ui_kit/tests/lvgl/*.cpp "$ROOT"/shell/{app_host,cover,ring_page,low_battery_page,dark_cover,dark_display,dark_screen,last_screen,leaving_texts,leaving_watch,lit_while_shown,sim_black_screen,steps_settings,usb_disk_overlay,watch_stage}.cpp
          "$ROOT"/shell/tests/lvgl/*.cpp "$ROOT/core/memory/tests/allocation_control.cpp" )
for TESTS in "$ROOT"/apps/*/tests/lvgl; do
    if [ -d "$TESTS" ]; then add_app "${TESTS%/tests/lvgl}"; fi
done

for FOLDER in "$@"; do run_on_lvgl "$FOLDER"; done
REACHED_THE_END=yes
