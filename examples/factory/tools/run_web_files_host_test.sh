#!/usr/bin/env bash
# Build and run the host test of the web tools that keep files on the card (accounts, Wardrive, rules, scripts), with a
# stand-in in place of the web server (web_files_host_server.cpp). Compiled with the address and UB sanitizers. Run from anywhere.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/test_folder.sh"

"$ROOT/tools/build_host_program.py" --out "$BUILD/test" -- \
    -std=c++17 -O1 -g -Wall -Wextra -Werror -fno-omit-frame-pointer \
    -fsanitize=address,undefined -fno-sanitize-recover=undefined \
    -DLIFECYCLE_HOST_TEST -DARDUINO_T_WATCH_S3_ULTRA -I"$ROOT" -I"$ROOT/shell/tests/lvgl_stub" -- \
    "$ROOT"/web_{json,tool_totp,tool_wardrive,tool_automation,tool_script}.cpp "$ROOT"/services/{locked_files/locked_files,one_time_codes/one_time_codes,power/power}.cpp \
    "$ROOT/tools/lifecycle_host_test.cpp" "$ROOT"/tools/web_files_host_{test,server}.cpp

run_tests "$BUILD/test"
REACHED_THE_END=yes
