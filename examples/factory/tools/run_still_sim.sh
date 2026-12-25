#!/usr/bin/env bash
# Start a simulator binary for screenshots: clock and sensor values frozen (sim_still.c), a fresh
# card and flash folder, and its own port. Stays in the foreground; stop it with Ctrl-C or kill.
#
#   tools/run_still_sim.sh <simulator binary> <port>
set -euo pipefail

PROGRAM="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"
PORT="$2"
TOOLS="$(cd "$(dirname "$0")" && pwd)"
RUN="$(mktemp -d "${TMPDIR:-/tmp}/still_sim.XXXXXX")"
trap 'rm -rf "$RUN"' EXIT

"${CC:-cc}" -dynamiclib -DSIM_STILL_LIBRARY -o "$RUN/still.dylib" "$TOOLS/sim_still.c"
"$TOOLS/make_test_card.sh" "$RUN"

cd "$RUN"
TZ=UTC TWATCH_SIM_WEB_PORT="$PORT" DYLD_INSERT_LIBRARIES="$RUN/still.dylib" "$PROGRAM" &
SIM=$!
trap 'kill "$SIM" 2>/dev/null; wait "$SIM" 2>/dev/null; rm -rf "$RUN"' EXIT
trap 'exit 0' INT TERM
wait "$SIM"
