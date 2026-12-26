#!/usr/bin/env bash
# Names the apps whose tests start tasks of their own (they include <thread>), one folder a line:
# run_lifecycle_host_test.sh runs all tests of these under the thread sanitizer too, so a new app needs no change there.
#
#   tools/apps_with_threads.sh [<folder with the apps>]
set -euo pipefail

APPS="${1:-$(cd "$(dirname "$0")/../apps" && pwd)}"
for APP in "$APPS"/*/; do
    if grep -qsE '^[[:space:]]*#[[:space:]]*include[[:space:]]*<thread>' "$APP"tests/*.cpp "$APP"tests/*.h; then
        echo "${APP%/}"
    fi
done
