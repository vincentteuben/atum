#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p .build
# C++ syntax, but link only the C runtime; no libc++ or exception runtime.
clang -std=c++17 -O2 -Wall -Wextra -fno-exceptions -fno-rtti -nostdlib++ vm.cpp -lc -o .build/vm.wasm
if [ "$#" -eq 0 ]; then
    set -- examples/0x0001_PRINT.BAS
fi
wasm .build/vm.wasm "$@"
