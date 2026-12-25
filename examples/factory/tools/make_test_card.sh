#!/usr/bin/env bash
# Build a fresh simulator card and flash in <folder>/sim_sd and <folder>/sim_flash, so a test run
# never touches the everyday card. The settings skip the first-run touch notice, which would
# cover the screen and swallow swipes.
#
#   tools/make_test_card.sh <folder>
set -euo pipefail

FOLDER="$1"
TOOLS="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$FOLDER/sim_sd" "$FOLDER/sim_flash/config"

python3 "$TOOLS/web_build.py" --install "$FOLDER/sim_sd" > /dev/null
cat > "$FOLDER/sim_flash/config/settings.json" <<'JSON'
{"version":1,"brightness":153,"screen_timeout_s":0,"theme":2,"ui_style":3,"timezone_offset_s":0,
"daylight_offset_s":0,"touch_guide_dismissed":true,"haptics":true}
JSON
