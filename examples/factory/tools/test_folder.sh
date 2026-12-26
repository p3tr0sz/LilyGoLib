# Sourced by the test scripts: BUILD is a folder of their own, as another run may be going on, deleted when they end.
#
# The bash of macOS (3.2) ends with 0, as if all were well, when a script with an EXIT trap stops at a syntax error or
# a variable that is not set; $? is 0 in the trap too. So a script says with its last line, REACHED_THE_END=yes, that it
# got there; without that it fails.

# Files of the simulator that need nothing but the computer, so the host tests use them as they are. Below examples/factory.
SIMULATED=( services/board/sim/board_lock.cpp services/background_task/sim/start_task_sim.cpp )

BUILD="$(mktemp -d "${TMPDIR:-/tmp}/$(basename "$0" .sh).XXXXXX")"
REACHED_THE_END=no

end_of_test() {     # <exit status so far>
    rm -rf "$BUILD"
    if [ "$1" = 0 ] && [ "$REACHED_THE_END" != yes ]; then
        echo "$(basename "$0") stopped before its last line" >&2
        exit 1
    fi
    exit "$1"
}
trap 'end_of_test $?' EXIT

run_tests() {       # <program>; fails also when a TEST() in its sources is not among those that ran
    "$1" | tee "$BUILD/said"
    sed -nE 's/^  (ok  |FAIL) //p' "$BUILD/said" | LC_ALL=C sort > "$BUILD/ran"
    LC_ALL=C sort "$1.tests" > "$BUILD/in_the_sources"         # written by build_host_program.py
    LC_ALL=C comm -23 "$BUILD/in_the_sources" "$BUILD/ran" > "$BUILD/did_not_run"
    if [ -s "$BUILD/did_not_run" ]; then
        echo "In the sources, but did not run (is a macro around them never set?):" >&2
        sed 's/^/  /' "$BUILD/did_not_run" >&2
        return 1
    fi
    [ -s "$BUILD/ran" ] || { echo "$(basename "$0"): no test ran" >&2; return 1; }
}
