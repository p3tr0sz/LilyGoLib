# Sourced by the test scripts: BUILD is a folder of their own, as another run may be going on, deleted when they end.
#
# The bash of macOS (3.2) ends with 0, as if all were well, when a script with an EXIT trap stops at a syntax error or
# a variable that is not set; $? is 0 in the trap too. So a script says with its last line, REACHED_THE_END=yes, that it
# got there; without that it fails.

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
