#!/usr/bin/env bash
# The app table (shell/tests/app_table_test.cpp) for the boards that run_lifecycle_host_test.sh does not
# build: a watch and a pager with every part (shell/tests/full_board/). Run from anywhere.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
# A folder of its own: another checkout may run its tests at the same time.
BUILD="$(mktemp -d "${TMPDIR:-/tmp}/app_table_host_test.XXXXXX")"
trap 'rm -rf "$BUILD"' EXIT
OUT="$BUILD/test"

"$ROOT/tools/old_app_stubs.sh" > "$OUT.old_apps.cpp"
SOURCES=( "$ROOT"/core/app/*.cpp "$ROOT/shell/app_catalog.cpp" "$ROOT/shell/old_app_adapter.cpp" \
          "$ROOT"/shell/old_apps/*.cpp "$ROOT/apps/app_list.cpp" "$OUT.old_apps.cpp" \
          "$ROOT"/lifecycle/{watch_parts,one_owner_part,owner_claim,resource_counter,refusal_switch,app_resource}.cpp \
          "$ROOT/shell/tests/app_table_test.cpp" "$ROOT/shell/tests/fake_board.cpp" "$ROOT/tools/lifecycle_host_test.cpp" )

run_on()
{
    local board="$1"
    shift
    echo "app table on a $board with every part"
    "${CXX:-c++}" -std=c++17 -O0 -Wall -Wextra -Werror -DLIFECYCLE_HOST_TEST -DAPP_TABLE_BOARD="$board" "$@" \
        -DARDUINO=10819 -DLILYGO_FACTORY_ENABLE_WALKIE=1 -DLILYGO_FACTORY_ENABLE_INA219=1 \
        -I"$ROOT" -I"$ROOT/shell/tests/lvgl_stub" -I"$ROOT/shell/tests/full_board" "${SOURCES[@]}" -o "$OUT"
    "$OUT"
}

run_on WATCH -DARDUINO_T_WATCH_S3_ULTRA -DARDUINO_LILYGO_LORA_SX1262
run_on PAGER -DARDUINO_T_LORA_PAGER -DARDUINO_LILYGO_LORA_CC1101
