#!/usr/bin/env bash
# Everything that needs no firmware build: the structure rules and the host tests. Run before
# every merge.
#
#   tools/run_checks.sh [ref]   ref: also refuse structure exceptions that ref does not have
set -euo pipefail

TOOLS="$(cd "$(dirname "$0")" && pwd)"
python3 "$TOOLS/check_architecture_test.py"
python3 "$TOOLS/check_architecture.py" ${1:+--against "$1"}
python3 "$TOOLS/app_titles_test.py"
"$TOOLS/run_lifecycle_host_test.sh"
"$TOOLS/run_wifi_station_host_test.sh"
"$TOOLS/run_app_table_host_test.sh"
"$TOOLS/run_ui_kit_host_test.sh"
"$TOOLS/run_display_speed_host_test.sh"
node --test --test-reporter=spec "$TOOLS/patient_request_test.mjs" "$TOOLS/watch_client_test.mjs" \
    "$TOOLS/soak_session_test.mjs" "$TOOLS/web_api_test_memory_test.mjs" "$TOOLS/monitor_memory_test.mjs" \
    "$TOOLS/program_blocks_test.mjs"
"$TOOLS/run_hw_config_host_test.sh"
node "$TOOLS/fresh_watch_test.mjs"
