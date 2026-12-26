#!/usr/bin/env bash
# The app table (shell/tests/app_table_test.cpp) for the boards that run_lifecycle_host_test.sh does not
# build: a watch and a pager with every part (shell/tests/full_board/). Run from anywhere.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${TMPDIR:-/tmp}/app_table_host_test"

"$ROOT/tools/old_app_stubs.sh" > "$OUT.old_apps.cpp"
SOURCES=( "$ROOT"/core/app/*.cpp "$ROOT/shell/app_catalog.cpp" "$ROOT/shell/old_app_adapter.cpp" \
          "$ROOT"/shell/old_apps/*.cpp "$ROOT/apps/app_list.cpp" "$OUT.old_apps.cpp" \
          "$ROOT/apps/qr-code/qr_code_app.cpp" "$ROOT/apps/qr-code/tests/no_screens.cpp" \
          "$ROOT/apps/ble-scanner/ble_scanner_app.cpp" "$ROOT/apps/ble-scanner/tests/no_screens.cpp" \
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
