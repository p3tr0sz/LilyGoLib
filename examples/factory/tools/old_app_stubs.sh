#!/usr/bin/env bash
# Writes C++ to stdout: empty entries and resource lists for the apps that are not rewritten yet, made from
# the names shell/old_apps/ uses. With them the real descriptions build on the computer, without LVGL.
set -euo pipefail

OLD_APPS="$(cd "$(dirname "$0")/.." && pwd)/shell/old_apps"
echo '#include "shell/old_app_adapter.h"'
grep -hoE 'extern app_t [a-z0-9_]+' "$OLD_APPS"/*.cpp | sort -u | sed 's/^extern //; s/$/ = {};/'
grep -hoE 'extern const app_resource_t \*const [a-z0-9_]+\[\]' "$OLD_APPS"/*.cpp | sort -u | sed 's/$/ = { nullptr };/'
