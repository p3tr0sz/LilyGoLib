#!/usr/bin/env bash
# The app table (shell/tests/app_table_test.cpp) for the boards that run_lifecycle_host_test.sh does not
# build: a watch and a pager with every part (shell/tests/full_board/). Run from anywhere.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/test_folder.sh"
OUT="$BUILD/test"

SOURCES=( "$ROOT"/core/app/*.cpp "$ROOT/shell/app_catalog.cpp" "$ROOT/shell/old_app_adapter.cpp" \
          "$ROOT"/shell/old_apps/*.cpp "$ROOT/apps/app_list.cpp" \
          "$ROOT"/core/lifecycle/{watch_parts,one_owner_part,owner_claim,part_hold,resource_counter,refusal_switch}.cpp \
          "$ROOT"/services/mesh/*.cpp "$ROOT"/services/mesh/tests/fake_shared_node.cpp "$ROOT"/services/kept_until_restart/*.cpp \
          "$ROOT/core/lifecycle/app_resource.cpp" "$ROOT/core/time/clock.cpp" \
          "$ROOT/shell/tests/app_table_test.cpp" "$ROOT/shell/tests/fake_board.cpp" "$ROOT/tools/lifecycle_host_test.cpp" )
for SCREENS in "$ROOT"/apps/*/tests/no_screens.cpp; do      # the apps rewritten already
    if [ -f "$SCREENS" ]; then SOURCES+=( "${SCREENS%/tests/no_screens.cpp}"/*_app.cpp "$SCREENS" ); fi
done

run_on()
{
    local board="$1"
    shift
    echo "app table on a $board with every part"
    "$ROOT/tools/old_app_stubs.sh" | "$ROOT/tools/build_host_program.py" --out "$OUT" --stdin-as old_apps.cpp -- \
        -std=c++17 -O0 -Wall -Wextra -Werror -DLIFECYCLE_HOST_TEST -DAPP_TABLE_BOARD="$board" "$@" \
        -DARDUINO=10819 -DLILYGO_FACTORY_ENABLE_WALKIE=1 -DLILYGO_FACTORY_ENABLE_INA219=1 \
        -I"$ROOT" -I"$ROOT/shell/tests/lvgl_stub" -I"$ROOT/shell/tests/full_board" -- "${SOURCES[@]}"
    run_tests "$OUT"
}

run_on WATCH -DARDUINO_T_WATCH_S3_ULTRA -DARDUINO_LILYGO_LORA_SX1262
run_on PAGER -DARDUINO_T_LORA_PAGER -DARDUINO_LILYGO_LORA_CC1101
REACHED_THE_END=yes
