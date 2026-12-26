#!/usr/bin/env bash
# Names the tests of core/, the services and the web server that start threads, one file a line: they include <thread>, or
# are called *_threads_test.cpp. run_lifecycle_host_test.sh runs them under the thread sanitizer too, so a new one needs no
# change there. Those of the apps: apps_with_threads.sh.
#
#   tools/tests_with_threads.sh [<firmware folder>]
set -euo pipefail

ROOT="${1:-$(cd "$(dirname "$0")/.." && pwd)}"
for TEST in "$ROOT"/{core,services}/*/tests/*_test.cpp "$ROOT"/tools/lifecycle_test_web_*.cpp; do
    [ -f "$TEST" ] || continue
    if [[ "$TEST" == *_threads_test.cpp ]] || grep -qE '^[[:space:]]*#[[:space:]]*include[[:space:]]*<thread>' "$TEST"; then
        echo "$TEST"
    fi
done
