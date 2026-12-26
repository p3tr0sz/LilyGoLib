#!/usr/bin/env bash
# Names the apps that work on several threads, one folder a line: their tests include <thread>, or they have a
# BackgroundTask. run_lifecycle_host_test.sh runs all tests of these under the thread sanitizer too, so a new app needs no
# change there.
#
#   tools/apps_with_threads.sh [<folder with the apps>]
set -euo pipefail

APPS="${1:-$(cd "$(dirname "$0")/../apps" && pwd)}"
for APP in "$APPS"/*/; do
    if grep -qsE '^[[:space:]]*#[[:space:]]*include[[:space:]]*<thread>' "$APP"tests/*.cpp "$APP"tests/*.h ||
       grep -qsE '^[[:space:]]*#[[:space:]]*include[[:space:]]*"services/background_task/' "$APP"application/*.{h,cpp}; then
        echo "${APP%/}"
    fi
done
