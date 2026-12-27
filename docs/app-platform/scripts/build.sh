#!/usr/bin/env bash
# build.sh <root name> <env> : build one environment of one build root in its own folder, one at a time
set -uo pipefail
R=/Users/piotrbartkiewicz/Development/app-platform-build
FREE_MB=$(df -m /System/Volumes/Data | awk 'NR==2 {print $4}')
[ "$FREE_MB" -ge 2500 ] || { echo "$1 $2 not built: only $FREE_MB MB of disk are free, the limit is 2500"; exit 75; }
cd "$R/$1/LilyGoLib-PlatformIO"
rm -f ../LilyGoLib/examples/factory/factory.ino.cpp
LOG="$R/$1/$2.log"
# One firmware build at a time, and one simulator build, which takes a minute, beside it: the others wait here.
case "$2" in emulator_*) LOCK="$R/simulator.lock" ;; *) LOCK="$R/build.lock" ;; esac
PLATFORMIO_BUILD_DIR="$PWD/.pio/build-$2" lockf -k "$LOCK" ~/.platformio/penv/bin/pio run -e "$2" > "$LOG" 2>&1; rc=$?
rm -f ../LilyGoLib/examples/factory/factory.ino.cpp
grep -E "error|Error|Undefined|undefined reference|referenced from" "$LOG" | head -20; grep -E "^(RAM|Flash):" "$LOG"; echo "$1 $2 rc=$rc"; exit $rc
