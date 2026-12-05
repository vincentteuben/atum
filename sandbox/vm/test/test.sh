#!/bin/sh
set -eu
# Run from sandbox/vm or sandbox/vm/test; no subshells or pipes.
if [ ! -f src/vm.cpp ]; then
    cd ..
fi
mkdir -p .build
if [ "${VM_NATIVE:-0}" = 1 ]; then
    binary=.build/vm
else
    binary=.build/vm.wasm
fi
if [ "${1:-}" != --no-build ]; then
    printf 'Building VM...\n'
    clang -std=c++17 -O2 -Wall -Wextra -fno-exceptions -fno-rtti -nostdlib++ src/main.cpp src/vm.cpp src/BasicCompiler.cpp -lc -o "$binary"
fi

check() {
    printf 'TEST: %s\n' "$1"
    printf '%s\n' "$2" > .build/expected.txt
    if [ "${VM_NATIVE:-0}" = 1 ]; then
        "$binary" "$1" > .build/actual.txt
    else
        wasm "$binary" "$1" > .build/actual.txt
    fi
    diff .build/expected.txt .build/actual.txt
    printf 'PASS: %s\n' "$1"
}

check examples/0x0001_PRINT.BAS "Hello World!"
check examples/0x0002_TIME_GET.BAS "00:00"
check examples/0x0003_TIME_SET.BAS "12:34"
printf 'All tests passed.\n'
