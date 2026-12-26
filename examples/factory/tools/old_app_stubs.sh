#!/usr/bin/env bash
# Writes C++ to stdout: entries and empty resource lists for the apps that are not rewritten yet, made from
# the names shell/old_apps/ uses. With them the real descriptions build on the computer, without LVGL. An app
# that is opened only writes its name to s_opened_old_app, so a test sees which one it was. The lists of
# core/lifecycle/watch_parts.cpp build on the computer, so those are the real ones.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OLD_APPS="$ROOT/shell/old_apps"
echo '#include "shell/old_app_adapter.h"'
echo 'extern const char *s_opened_old_app;'
echo 'const char *s_opened_old_app = "";'
grep -hoE 'extern app_t [a-z0-9_]+' "$OLD_APPS"/*.cpp | sort -u | \
    sed 's/^extern app_t \(.*\)$/app_t \1 = { [](lv_obj_t *) { s_opened_old_app = "\1"; }, nullptr, nullptr };/'
grep -hoE 'extern const app_resource_t \*const [a-z0-9_]+\[\]' "$OLD_APPS"/*.cpp | sort -u | \
    while read -r list; do
        grep -qF "${list#extern } =" "$ROOT/core/lifecycle/watch_parts.cpp" || echo "$list = { nullptr };"
    done
