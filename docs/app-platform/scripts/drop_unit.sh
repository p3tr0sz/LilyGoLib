#!/usr/bin/env bash
# drop_unit.sh <name>: remove a merged unit's worktrees and branch (refuses unmerged work)
set -euo pipefail
R=/Users/piotrbartkiewicz/Development/app-platform-build
git -C "$R/main/LilyGoLib" merge-base --is-ancestor "unit/$1" feat/app-platform
git -C "$R/main/LilyGoLib" worktree remove "$R/$1/LilyGoLib"
git -C "$R/main/LilyGoLib-PlatformIO" worktree remove --force "$R/$1/LilyGoLib-PlatformIO"
git -C "$R/main/LilyGoLib" branch -d "unit/$1"
rm -rf "$R/$1"
