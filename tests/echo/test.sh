#!/bin/sh
set -eu

cd "$(dirname "$0")/../.."
if [ "$#" -eq 0 ]; then
    make build/echo
fi
echo_bin=${1:-"$PWD/build/echo"}

tmp=$(mktemp -d "$PWD/build/echo.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
cd "$tmp"

fail() {
    printf 'FAIL: %s\n' "$1" >&2
    exit 1
}

check_output() {
    name=$1
    printf '%b' "$2" >expected
    shift 2

    "$echo_bin" "$@" >actual 2>err || fail "$name failed"
    cmp expected actual || fail "$name"
    [ ! -s err ] || fail "$name wrote to stderr"
    printf 'ok - %s\n' "$name"
}

check_options() {
    for option in "$1" "$2"; do
        "$echo_bin" "$option" >"out$option" 2>err || fail "$option failed"
        [ ! -s err ] || fail "$option wrote to stderr"
    done
    grep -Eq "$3" "out$1" || fail "unexpected output for $1"
    cmp "out$1" "out$2" || fail "$1 and $2 differ"
    printf 'ok - %s and %s\n' "$1" "$2"
}

check_output 'no arguments' '\n'
check_output 'single argument' 'hello\n' hello
check_output 'multiple arguments' 'hello world\n' hello world
check_output 'empty argument' '\n' ''
check_output 'spaces and empty arguments' ' a b  c \n' '' 'a b' '' c ''
check_output '-n alone' '' -n
check_output 'no trailing newline' 'hello world' -n hello world
check_output 'literal -n after text' 'hello -n\n' hello -n
check_output 'literal options' '--help --version\n' --help --version
check_output 'literal format and escapes' '%s\\n\n' '%s\n'
check_options --help -h '^Usage: '
check_options --version -v '^echo \(boreutils\) [0-9]+\.[0-9]+$'

long=$(printf '%016384d' 0)
check_output 'long line' "start $long end\n" start "$long" end

if [ -c /dev/full ] && [ -w /dev/full ]; then
    check_write_error() {
        name=$1
        shift
        status=0
        "$echo_bin" "$@" >/dev/full 2>err || status=$?
        [ "$status" -eq 1 ] || fail "$name exited with $status, expected 1"
        grep -Fq 'echo: write error' err || fail "$name missing error message"
        printf 'ok - %s\n' "$name"
    }

    check_write_error 'buffered write error' hello
    check_write_error 'long write error' -n "$long"
    check_write_error 'help write error' --help
    check_write_error 'version write error' --version
fi
