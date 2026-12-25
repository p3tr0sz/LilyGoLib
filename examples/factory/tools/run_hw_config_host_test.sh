#!/usr/bin/env bash
# Build and run the host test of the settings files (examples/factory/hw_config.cpp), as the simulator has them: the
# internal flash and the SD card are two folders. Compiled with the address and UB sanitizers. Run from anywhere.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="$(mktemp -d "${TMPDIR:-/tmp}/hw_config_host_test.XXXXXX")"
trap 'rm -rf "$BUILD"' EXIT

"$ROOT/tools/build_host_program.py" --out "$BUILD/test" -- \
    -std=c++17 -O1 -g -Wall -Wextra -Wno-ignored-qualifiers -Werror -fno-omit-frame-pointer \
    -fsanitize=address,undefined -fno-sanitize-recover=undefined \
    -DLIFECYCLE_HOST_TEST -DHW_CONFIG_HOST_TEST -I"$ROOT" -- "$ROOT/hw_config.cpp" \
    "$ROOT/tools/lifecycle_host_test.cpp" "$ROOT/tools/hw_config_host_test.cpp" \
    "$ROOT/core/memory/tests/allocation_control.cpp"

TWATCH_SIM_FLASH="$BUILD/flash" TWATCH_SIM_SD="$BUILD/card" "$BUILD/test"
