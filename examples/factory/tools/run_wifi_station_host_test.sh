#!/usr/bin/env bash
# Build and run the host test of the watch's Wi-Fi station file, lifecycle/resources/wifi_resource_esp.cpp,
# on a fake Arduino core (tools/wifi_station_host/). The file includes five firmware headers by
# path, so it is built where links lead to lifecycle/ and, in their place, to a small stand-in. Run from anywhere.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
. "$ROOT/tools/test_folder.sh"
HOST="$ROOT/tools/wifi_station_host"
# The links stay where they are, unlike BUILD, so that only what changed is compiled again. They lead to this worktree,
# so they are not in HOST_TEST_BUILD, which another worktree may use at the same time.
LINKS="$ROOT/../../build/wifi_station"

link_to() {         # <file> <link>; untouched when it is right, as another run may be reading it
    [ "$(readlink "$2")" = "$1" ] || ln -sf "$1" "$2"
}

mkdir -p "$LINKS/lifecycle/resources"
for FILE in "$ROOT"/lifecycle/*.{h,cpp} \
            "$ROOT"/lifecycle/resources/{wifi_{resource_esp.cpp,resource.cpp,resource.h,runner.h,station.h},web_link_gate.{h,cpp},wifi_other_users.h}; do
    link_to "$FILE" "$LINKS/${FILE#"$ROOT"/}"
done
for HEADER in hal_interface web_server web_provision web_requests web_tools; do
    link_to "$HOST/firmware_stubs.h" "$LINKS/$HEADER.h"
done

SOURCES=( "$LINKS"/lifecycle/resources/{wifi_resource,wifi_resource_esp,web_link_gate}.cpp "$HOST"/*.cpp )
for BLOCK in app_lease app_resource open_app_lease pause_log refusal_switch resource_chain resource_gate station_log \
             station_recovery station_rejoin; do
    SOURCES+=( "$LINKS/lifecycle/$BLOCK.cpp" )
done
"$ROOT/tools/build_host_program.py" --out "$BUILD/test" -- \
    -std=c++17 -O1 -g -Wall -Wextra -Werror -fno-omit-frame-pointer \
    -fsanitize=address,undefined -fno-sanitize-recover=undefined \
    -DARDUINO -DWIFI_STATION_HOST_TEST -I"$LINKS" -I"$HOST" -- "${SOURCES[@]}"

run_tests "$BUILD/test"
REACHED_THE_END=yes
