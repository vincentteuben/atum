#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
sh build.sh --build-only

vm() {
    if [ "${VM_NATIVE:-0}" = 1 ]; then
        .build/vm "$@"
    else
        wasm .build/vm.wasm "$@"
    fi
}

eq() {
    actual=$(cat)
    if [ "$actual" != "$1" ]; then
        printf 'FAIL: expected [%s], got [%s]\n' "$1" "$actual" >&2
        return 1
    fi
}

check() {
    # Capture the VM exit status before comparing its output.
    output=$(vm "$1") || { printf 'FAIL: %s\n' "$1" >&2; return 1; }
    printf '%s\n' "$output" | eq "$2"
    printf 'PASS: %s\n' "$1"
}

check examples/0x0001_PRINT.BAS "Hello World!"
check examples/0x0002_TIME_GET.BAS "00:00"
check examples/0x0003_TIME_SET.BAS "12:34"
