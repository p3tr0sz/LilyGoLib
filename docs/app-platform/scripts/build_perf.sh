#!/usr/bin/env bash
# build_perf.sh <root name>: the measuring build of the watch (-D LILYGO_DISP_PERF: stays awake, prints the PIN on
# serial, has /api/_dev/soak), in a build folder of its own
set -uo pipefail
R=/Users/piotrbartkiewicz/Development/app-platform-build
cd "$R/$1/LilyGoLib-PlatformIO"
rm -f ../LilyGoLib/examples/factory/factory.ino.cpp
LOG="$R/$1/perf.log"
PLATFORMIO_BUILD_FLAGS="-D LILYGO_DISP_PERF" PLATFORMIO_BUILD_DIR="$PWD/.pio/build-perf" ~/.platformio/penv/bin/pio run -e twatch_ultra > "$LOG" 2>&1; rc=$?
rm -f ../LilyGoLib/examples/factory/factory.ino.cpp
grep -E "error|Error" "$LOG" | head -20; grep -E "^(RAM|Flash):" "$LOG"; echo "$1 perf rc=$rc"; exit $rc
