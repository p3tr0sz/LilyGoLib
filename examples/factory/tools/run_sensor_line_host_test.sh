#!/usr/bin/env bash
# Build and run the host test of when a sensor is read: src/sensor/SensorLineWatch.cpp of the library, whose tests are in
# tests/, two folders up. Compiled with the address and UB sanitizers. Run from anywhere.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/test_folder.sh"
LIBRARY="$ROOT/../.."

"$ROOT/tools/build_host_program.py" --out "$BUILD/test" -- \
    -std=c++17 -O1 -g -Wall -Wextra -Werror -fno-omit-frame-pointer \
    -fsanitize=address,undefined -fno-sanitize-recover=undefined \
    -DLIFECYCLE_HOST_TEST -I"$ROOT" -I"$LIBRARY" -- \
    "$LIBRARY/src/sensor/SensorLineWatch.cpp" "$LIBRARY/tests/sensor_line_host_test.cpp" "$ROOT/tools/lifecycle_host_test.cpp"

run_tests "$BUILD/test"
REACHED_THE_END=yes
