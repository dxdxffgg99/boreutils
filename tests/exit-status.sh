#!/bin/sh
set -eu

program=$1
expected_status=$2
shift 2

cd "$(dirname "$0")/.."
if [ "$#" -eq 0 ]; then
    make "build/$program"
    set -- "$PWD/build/$program"
fi
binary=$1

export LC_ALL=C
tmp=$(mktemp -d "${TMPDIR:-/tmp}/$program.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM

fail() {
    printf 'FAIL: %s: %s\n' "$program" "$1" >&2
    exit 1
}

run() {
    status=0
    "$binary" "$@" >"$tmp/out" 2>"$tmp/err" || status=$?
    [ "$status" -eq "$expected_status" ] ||
        fail "status $status, expected $expected_status (arguments: $*)"
    [ ! -s "$tmp/err" ] || fail "unexpected stderr (arguments: $*)"
}

check_silent() {
    description=$1
    shift

    run "$@"
    [ ! -s "$tmp/out" ] || fail "$description produced stdout"
    printf 'ok - %s: %s\n' "$program" "$description"
}

check_options() {
    run "$1"
    grep -Eq "$3" "$tmp/out" || fail "unexpected output for $1"
    cp "$tmp/out" "$tmp/long"
    run "$2"
    cmp "$tmp/long" "$tmp/out" || fail "$1 and $2 differ"
    printf 'ok - %s: %s and %s\n' "$program" "$1" "$2"
}

check_silent 'no arguments'
check_silent 'empty argument' ''
check_silent 'operands are ignored' first second
check_silent 'unknown option is ignored' --unknown
check_silent 'options are ignored with other arguments' --help --version
check_options --help -h '^Usage: '
check_options --version -v "^$program [(]boreutils[)] [0-9]+[.][0-9]+$"

if [ -c /dev/full ] && [ -w /dev/full ]; then
    for option in --help --version; do
        status=0
        "$binary" "$option" >/dev/full 2>"$tmp/err" || status=$?
        [ "$status" -eq 1 ] || fail "$option: write error exited with $status"
        grep -Fq 'write error' "$tmp/err" || fail "$option: missing write error"
        printf 'ok - %s: write error (%s)\n' "$program" "$option"
    done
fi
