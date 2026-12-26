#!/usr/bin/env bash
# Build and run the host test of the watch's Wi-Fi station file, services/wifi/esp/wifi_resource_esp.cpp,
# on a fake Arduino core (tools/wifi_station_host/). The file includes three firmware headers by
# path, so it is built where links lead to ours and, in their place, to a small stand-in. Run from anywhere.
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

mkdir -p "$LINKS"/{core/lifecycle,services/wifi/{esp,hal},services/web_desktop}
for FILE in "$ROOT"/core/lifecycle/*.{h,cpp} "$ROOT"/services/wifi/{*.h,station_*.cpp} \
            "$ROOT"/services/wifi/{esp/wifi_resource_esp,hal/wifi_resource}.cpp \
            "$ROOT/services/web_desktop/web_link_gate.h" "$ROOT/web_link_gate.cpp"; do
    link_to "$FILE" "$LINKS/${FILE#"$ROOT"/}"
done
for HEADER in hal_interface web_server web_requests; do
    link_to "$HOST/firmware_stubs.h" "$LINKS/$HEADER.h"
done

SOURCES=( "$LINKS"/services/wifi/{hal/wifi_resource,esp/wifi_resource_esp}.cpp "$LINKS/web_link_gate.cpp"
          "$LINKS"/services/wifi/station_{log,recovery,rejoin}.cpp "$HOST"/*.cpp )
for BLOCK in app_lease app_resource open_app_lease pause_log refusal_switch resource_chain resource_gate; do
    SOURCES+=( "$LINKS/core/lifecycle/$BLOCK.cpp" )
done
"$ROOT/tools/build_host_program.py" --out "$BUILD/test" -- \
    -std=c++17 -O1 -g -Wall -Wextra -Werror -fno-omit-frame-pointer \
    -fsanitize=address,undefined -fno-sanitize-recover=undefined \
    -DARDUINO -DWIFI_STATION_HOST_TEST -I"$LINKS" -I"$HOST" -- "${SOURCES[@]}"

run_tests "$BUILD/test"
REACHED_THE_END=yes
