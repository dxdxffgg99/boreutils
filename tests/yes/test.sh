#!/bin/sh
set -eu

cd "$(dirname "$0")/../.."
if [ "$#" -eq 0 ]; then
    make build/yes
fi
yes=${1:-"$PWD/build/yes"}
timeout_bin=$(command -v gtimeout || command -v timeout)
head_bin=$(command -v ghead || command -v head)

tmp=$(mktemp -d "$PWD/build/yes.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
cd "$tmp"
mkfifo stream

fail() {
    printf 'FAIL: %s\n' "$1" >&2
    exit 1
}

check_output() {
    name=$1
    printf '%s\n' "$2" "$2" "$2" >expected
    shift 2

    bytes=$(wc -c <expected)
    "$timeout_bin" 5 "$yes" "$@" >stream 2>err &
    producer=$!
    sample_status=0
    status=0

    # Keep the FIFO open until yes stops, even after head has read its sample.
    # Closing it early can produce EPIPE if the runner inherits SIGPIPE ignored.
    {
        "$head_bin" -c "$bytes" >actual || sample_status=$?
        kill -TERM "$producer" 2>/dev/null || :
        wait "$producer" 2>/dev/null || status=$?
    } <stream

    if [ -s err ]; then
        cat err >&2
        fail "$name wrote to stderr"
    fi
    [ "$sample_status" -eq 0 ] || fail "$name could not read output"
    [ "$(kill -l "$status" 2>/dev/null)" = TERM ] ||
        fail "$name: producer exited with status $status instead of SIGTERM"
    cmp expected actual || fail "$name"
    printf 'ok - %s\n' "$name"
}

check_options() {
    for option in "$1" "$2"; do
        "$timeout_bin" 5 "$yes" "$option" >"out$option" 2>err || fail "$option failed"
        [ ! -s err ] || fail "$option wrote to stderr"
    done
    grep -Eq "$3" "out$1" || fail "unexpected output for $1"
    cmp "out$1" "out$2" || fail "$1 and $2 differ"
    printf 'ok - %s and %s\n' "$1" "$2"
}

check_output 'default' 'y'
check_output 'single argument' 'hello' hello
check_output 'multiple arguments' 'hello world' hello world
check_output 'empty argument' '' ''
check_output 'spaces and empty arguments' 'a b  c' 'a b' '' c
check_output 'separator alone' 'y' --
check_output 'literal options' '--help -v --' -- --help -v --
check_output 'separator after text' 'hello --version' hello -- --version

long=$(printf '%016384d' 0)
check_output 'long line' "start $long end" start "$long" end

ulimit -f 128
check_options --help -h '^Usage: '
check_options --version -v '^yes \(boreutils\) [0-9]+\.[0-9]+$'

status=0
"$timeout_bin" 5 "$yes" --unknown >out 2>err || status=$?
[ "$status" -eq 1 ] || fail "--unknown exited with $status, expected 1"
[ ! -s out ] || fail '--unknown wrote to stdout'
grep -Fq "Unknown option '--unknown'" err || fail 'missing error for --unknown'
printf 'ok - unknown option\n'

if [ -c /dev/full ] && [ -w /dev/full ]; then
    for mode in default hello --help --version; do
        set -- "$mode"
        [ "$mode" != default ] || set --
        status=0
        "$timeout_bin" 5 "$yes" "$@" >/dev/full 2>err || status=$?
        [ "$status" -eq 1 ] || fail "$mode: write error exited with $status, expected 1"
        grep -Fq 'yes: write error' err || fail "$mode: missing write error message"
        printf 'ok - write error (%s)\n' "$mode"
    done
fi
