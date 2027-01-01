#!/usr/bin/env bash
# Build and run the host tests of the library, which are in tests/, two folders up: when a sensor is read, how the BHI260AP is
# started and what it tells, with stand-ins for Arduino and SensorLib, and how the watch sleeps with its radio on. Compiled with
# the address and UB sanitizers. Run from anywhere.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/test_folder.sh"
LIBRARY="$ROOT/../.."

"$ROOT/tools/build_host_program.py" --out "$BUILD/test" -- \
    -std=c++17 -O1 -g -Wall -Wextra -Werror -fno-omit-frame-pointer \
    -fsanitize=address,undefined -fno-sanitize-recover=undefined \
    -DLIFECYCLE_HOST_TEST -DARDUINO_T_WATCH_S3_ULTRA -I"$LIBRARY/tests/stand_ins" -I"$ROOT" -I"$LIBRARY" -- \
    "$LIBRARY/src/sensor/SensorLineWatch.cpp" "$LIBRARY/src/sensor/Bhi260Signal.cpp" \
    "$LIBRARY/src/radio/RadioSleep.cpp" "$LIBRARY"/tests/*_host_test.cpp "$ROOT/tools/lifecycle_host_test.cpp"

run_tests "$BUILD/test"
REACHED_THE_END=yes
