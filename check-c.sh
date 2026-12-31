#!/bin/sh
set -eu
unset CDPATH

cd "$(dirname "$0")"
case ${TMPDIR:-/tmp} in
    /*) ;;
    *) TMPDIR=$PWD/$TMPDIR ;;
esac
out=$(mktemp -d "${TMPDIR:-/tmp}/c2000-labs.XXXXXXXX")
trap 'rm -rf "$out"' 0
trap 'exit 1' HUP INT TERM

build() {
    "${CC:-cc}" -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc "$@" -lm
}

part=1
while [ "$part" -le 34 ]; do
    number=$(printf '%02d' "$part")
    set -- "$number"-*/
    if [ "$#" -ne 1 ] || [ ! -d "$1" ]; then
        echo "Expected one directory for part $number" >&2
        exit 1
    fi
    echo "Checking ${1%/}"
    (
        cd "$1"
        build src/*.c -o "$out/lab"
        "$out/lab"
        status=0
        "$out/lab" --fault || status=$?
        if [ "$status" -ne 1 ]; then
            echo "Expected --fault to exit 1, got $status" >&2
            exit 1
        fi
        build -DLAB_NO_MAIN src/*.c tests/*.c -o "$out/test"
        "$out/test"
    )
    part=$((part + 1))
done
rm -rf "$out"
trap - 0
echo "All 34 C11 labs passed."
