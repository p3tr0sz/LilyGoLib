#!/usr/bin/env bash
# shots.sh <program> <port> <out dir> [--app X]: start a still simulator, take the screenshots, stop it
T=/Users/piotrbartkiewicz/Development/LilyGoLib/.claude/worktrees/bridge-cse_01YN796fZYKMH4U94jWUabu3/examples/factory/tools
P="$1"; PORT="$2"; OUT="$3"; shift 3
"$T/run_still_sim.sh" "$P" "$PORT" > "$OUT.sim.log" 2>&1 & W=$!
node "$T/app_screenshots.mjs" take --url "http://localhost:$PORT" --out "$OUT" "$@"
kill $W; wait $W 2>/dev/null
