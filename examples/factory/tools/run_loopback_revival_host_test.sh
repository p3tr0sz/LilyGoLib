#!/usr/bin/env bash
# Build and run the host test of services/web_desktop/esp/loopback_revival.cpp, a file for the watch, on a model of lwIP's
# loopback and of esp_timer (tools/loopback_revival_host/). Run from anywhere.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/test_folder.sh"
HOST="$ROOT/tools/loopback_revival_host"

"$ROOT/tools/build_host_program.py" --out "$BUILD/test" -- \
    -std=c++17 -O1 -g -Wall -Wextra -Werror -fno-omit-frame-pointer \
    -fsanitize=address,undefined -fno-sanitize-recover=undefined \
    -DARDUINO -DLOOPBACK_REVIVAL_HOST_TEST -I"$ROOT" -I"$HOST" -- \
    "$ROOT/services/web_desktop/esp/loopback_revival.cpp" "$HOST"/*.cpp

run_tests "$BUILD/test"
REACHED_THE_END=yes
