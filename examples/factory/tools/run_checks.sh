#!/usr/bin/env bash
# Everything that needs no firmware build: the structure rules and the host tests. Run before
# every merge.
#
#   tools/run_checks.sh [ref]   ref: also refuse structure exceptions that ref does not have
#
# Tests are found by their names: *_test.py, run_*_test.sh and *_test.mjs in tools/, and *_test.mjs in the tests/ folder
# of an app. One that needs something not every computer has, such as a simulator, says so in a comment line of its own,
# "Not in run_checks.sh: <what it needs>.", and is only listed at the end. A test without that line runs here, so
# forgetting it is noticed.
set -euo pipefail

TOOLS="$(cd "$(dirname "$0")" && pwd)"
NOT_RUN=()

runs_here() {               # <test>; one that does not is noted for the list at the end
    local needs
    needs="$(sed -nE 's%^(#|//) Not in run_checks\.sh: %%p' "$1")"
    [ -z "$needs" ] || { NOT_RUN+=( "  $(basename "$1") $needs" ); return 1; }
}

for TEST in "$TOOLS"/*_test.py; do
    if runs_here "$TEST"; then python3 "$TEST"; fi
done
python3 "$TOOLS/check_architecture.py" ${1:+--against "$1"}
for TEST in "$TOOLS"/run_*_test.sh; do
    if runs_here "$TEST"; then "$TEST"; fi
done

NODE_TESTS=()               # those that use node's own test runner run in it together
for TEST in "$TOOLS"/*_test.mjs "$TOOLS"/../apps/*/tests/*_test.mjs; do
    [ -f "$TEST" ] && runs_here "$TEST" || continue
    if grep -q "from 'node:test'" "$TEST"; then NODE_TESTS+=( "$TEST" ); else node "$TEST"; fi
done
if [ ${#NODE_TESTS[@]} -gt 0 ]; then node --test --test-reporter=spec "${NODE_TESTS[@]}"; fi

if [ ${#NOT_RUN[@]} -gt 0 ]; then printf '%s\n' "not run here:" "${NOT_RUN[@]}"; fi
