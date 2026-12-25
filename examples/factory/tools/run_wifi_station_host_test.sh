#!/usr/bin/env bash
# Build and run the host test of the watch's Wi-Fi station file, lifecycle/resources/wifi_resource_esp.cpp,
# on a fake Arduino core (tools/wifi_station_host/). The file includes four big firmware headers by
# path, so it is built from a copy of lifecycle/ with a small stand-in beside it. Run from anywhere.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
HOST="$ROOT/tools/wifi_station_host"
# A folder of its own: another checkout may run its tests at the same time.
OUT="$(mktemp -d "${TMPDIR:-/tmp}/wifi_station_host_test.XXXXXX")"
trap 'rm -rf "$OUT"' EXIT

mkdir -p "$OUT/lifecycle/resources"
cp "$ROOT"/lifecycle/*.{h,cpp} "$OUT/lifecycle/"
cp "$ROOT"/lifecycle/resources/wifi_{resource_esp.cpp,resource.cpp,resource.h,runner.h,station.h} "$OUT/lifecycle/resources/"
for header in hal_interface web_server web_provision web_tools; do
    cp "$HOST/firmware_stubs.h" "$OUT/$header.h"
done

LIFECYCLE=()
for block in app_lease app_resource resource_chain resource_gate station_log station_recovery station_rejoin; do
    LIFECYCLE+=("$OUT/lifecycle/$block.cpp")
done
"${CXX:-c++}" -std=c++17 -O1 -g -Wall -Wextra -Werror -fno-omit-frame-pointer \
    -fsanitize=address,undefined -fno-sanitize-recover=undefined \
    -DARDUINO -DWIFI_STATION_HOST_TEST -I"$OUT" -I"$HOST" \
    "${LIFECYCLE[@]}" "$OUT"/lifecycle/resources/wifi_resource{,_esp}.cpp \
    "$HOST"/{fake_wifi,wifi_station_host_test}.cpp -o "$OUT/test"

"$OUT/test"
