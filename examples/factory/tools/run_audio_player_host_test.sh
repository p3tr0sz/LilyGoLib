#!/usr/bin/env bash
# Build and run the host test of the end of a sound on the watch: the files that start, stop and pause the player's task,
# over a FreeRTOS of threads (tools/audio_player_host/). With the address and undefined-behaviour sanitizers, and again with
# the thread sanitizer. Run from anywhere.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/test_folder.sh"
HOST="$ROOT/tools/audio_player_host"            # before ROOT: its hal_interface.h takes the place of the real one

SOURCES=( "$HOST"/*.cpp "$ROOT/tools/lifecycle_host_test.cpp" "$ROOT/services/board/esp/board_lock.cpp"
          "$ROOT/core/lifecycle/lock_break.cpp" "$ROOT"/services/audio/esp/audio_{worker,pause}_esp.cpp
          "$ROOT"/core/lifecycle/{announced_pause,app_lease,app_resource,one_owner_part,owner_claim,part_hold}.cpp
          "$ROOT"/core/lifecycle/{refusal_switch,resource_chain,resource_counter,resource_gate}.cpp
          "$ROOT"/core/lifecycle/{watch_parts,worker_state}.cpp
          "$ROOT/services/service_pauses/hal/service_pauses.cpp" )
for SANITIZERS in address,undefined thread; do
    echo "with the sanitizers: $SANITIZERS"
    "$ROOT/tools/build_host_program.py" --out "$BUILD/$SANITIZERS" -- \
        -std=c++17 -O1 -g -Wall -Wextra -Werror -fno-omit-frame-pointer \
        -fsanitize="$SANITIZERS" -fno-sanitize-recover=undefined \
        -DARDUINO -DLIFECYCLE_HOST_TEST -DAUDIO_PLAYER_HOST_TEST -I"$HOST" -I"$ROOT" -- "${SOURCES[@]}"
    run_tests "$BUILD/$SANITIZERS"
done
REACHED_THE_END=yes
