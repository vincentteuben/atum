#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p .build
# Use the same libc-only C++ build on a-Shell and native Linux.
if [ "${VM_NATIVE:-0}" = 1 ]; then
    binary=.build/vm
else
    binary=.build/vm.wasm
fi
clang -std=c++17 -O2 -Wall -Wextra -fno-exceptions -fno-rtti -nostdlib++ vm.cpp -lc -o "$binary"
if [ "${1:-}" = --build-only ]; then
    exit 0
fi
if [ "$#" -eq 0 ]; then
    set -- examples/0x0001_PRINT.BAS
fi
if [ "${VM_NATIVE:-0}" = 1 ]; then
    "$binary" "$@"
else
    wasm "$binary" "$@"
fi
