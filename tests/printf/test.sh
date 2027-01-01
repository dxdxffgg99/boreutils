#!/bin/sh
set -eu

cd "$(dirname "$0")/../.."
if [ "$#" -eq 0 ]; then
    make build/printf
fi
printf_bin=${1:-"$PWD/build/printf"}

export LC_ALL=C
tmp=$(mktemp -d "$PWD/build/printf.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
cd "$tmp"

fail() {
    printf 'FAIL: %s\n' "$1" >&2
    exit 1
}

check_output() {
    name=$1
    # Use a fixed test format: some shells truncate %b at an embedded NUL.
    printf "$2" >expected
    shift 2

    "$printf_bin" "$@" >actual 2>err || fail "$name failed"
    cmp expected actual || fail "$name"
    [ ! -s err ] || fail "$name wrote to stderr"
    printf 'ok - %s\n' "$name"
}

check_failure() {
    name=$1
    shift
    if "$printf_bin" "$@" >actual 2>err; then
        fail "$name unexpectedly succeeded"
    fi
    [ -s err ] || fail "$name missing diagnostic"
    printf 'ok - %s\n' "$name"
}

check_output 'dynamic width and precision with format reuse' \
    '[   abc][xy   ]' '[%*.*s]' 6 3 abcdef -5 -1 xy
check_output 'dynamic precision on a number' '0012' '%.*d' 4 12
check_output 'missing dynamic operands default to zero' '0:' '%*d:%.*s'
check_output 'zero dynamic precision' '[]' '[%.*s]' 0 abc
check_failure 'invalid dynamic width' '%*s' nope abc
check_failure 'out-of-range dynamic precision' '%.*s' 99999999999999999999 abc

check_output 'format hexadecimal and octal byte escapes' \
    'AB\0043\000C' '\x41\102\x4\63\000C'
check_output 'unknown format escape and trailing backslash' \
    '\\%%s\\' '\%s\'
check_output 'argument escapes and embedded NUL' \
    'AB\000\n\\z|%%s' '%b|%b' '\x41\0102\0\n\z' '%s'
check_output 'stop output from %b' 'before:abc' 'before:%b:after' 'abc\cdef' again
check_output 'stop output from format' 'abc' 'abc\c%s' again
check_failure 'invalid hex escape in format' '\xZ'
check_failure 'invalid hex escape in %b' '%b' '\x'

check_output 'quote safe and empty arguments' "simple-123|''" '%q|%q' simple-123 ''
literal="a b'\"\$HOME; *
last line"
quoted=$("$printf_bin" '%q' "$literal") || fail '%q failed'
printf '<%s>' "$literal" >expected
sh -c "printf '<%s>' $quoted" >actual || fail '%q shell parsing'
cmp expected actual || fail '%q round trip'
printf 'ok - %%q round trip\n'

check_output 'default wide character and string' '[\000][]' '[%lc][%ls]'

utf8_locale=$(locale -a | LC_ALL=C awk 'tolower($0) ~ /utf-?8/ {print; exit}')
if [ -n "$utf8_locale" ]; then
    LC_ALL=$utf8_locale check_failure 'invalid UTF-8 wide string' \
        '%ls' "$(printf '\377')"
    LC_ALL=$utf8_locale check_failure 'invalid UTF-8 wide character' \
        '%lc' "$(printf '\303')"
    LC_ALL=$utf8_locale check_output 'wide character and wide string' \
        '[한][漢字]' '[%lc][%ls]' 한글 漢字
    LC_ALL=$utf8_locale check_output 'wide string precision does not split a character' \
        '[  한][]' '[%*.*ls][%.2ls]' 5 4 한글 한글
else
    printf 'skip - UTF-8 locale unavailable\n'
fi
