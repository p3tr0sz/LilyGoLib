#!/usr/bin/env bash
# new_unit.sh <name> [base]: a source worktree on branch unit/<name> from base (default feat/app-platform), plus its own build project
set -euo pipefail
R=/Users/piotrbartkiewicz/Development/app-platform-build
git -C "$R/main/LilyGoLib" worktree add -q -b "unit/$1" "$R/$1/LilyGoLib" "${2:-feat/app-platform}"
git -C "$R/main/LilyGoLib-PlatformIO" worktree add -q --detach "$R/$1/LilyGoLib-PlatformIO" feat/app-platform
cd "$R/$1/LilyGoLib-PlatformIO"; mkdir -p .pio
cp -Rc "$R/main/LilyGoLib-PlatformIO/.pio/libdeps" .pio/libdeps
sed -i '' "s#$R/main/#$R/$1/#" .pio/libdeps/*/LilyGoLib.pio-link
echo "$R/$1"
